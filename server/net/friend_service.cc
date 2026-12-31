#include "server/net/friend_service.h"

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "absl/log/log.h"
#include "absl/status/status.h"
#include "tracy/Tracy.hpp"

#include "common/protocol/messages.h"
#include "server/world/levels.h"

namespace nanommo {

FriendService::FriendService(std::string world, StorageThread& storage,
                             Copies& copies, Clients& clients,
                             const GuildService& guilds)
    : world_(std::move(world)),
      storage_(storage),
      copies_(copies),
      clients_(clients),
      guilds_(guilds) {}

absl::StatusOr<FriendService::List> FriendService::Read(
    Stores& stores, const std::string& world, uint32_t id) {
  absl::StatusOr<List> list = stores.friends.Of(id);
  if (!list.ok() || list->empty()) {
    return list;
  }
  std::vector<uint32_t> ids;
  ids.reserve(list->size());
  std::ranges::transform(*list, std::back_inserter(ids), &protocol::Friend::id);
  const std::set<uint32_t> playing = stores.cache.Playing(world, ids);
  for (protocol::Friend& listed : *list) {
    listed.set_online(playing.contains(listed.id()));
  }
  return list;
}

void FriendService::Add(uint32_t id, absl::StatusOr<List> list) {
  if (!list.ok()) {
    LOG(ERROR) << "couldn't load player " << id
               << "'s friends: " << list.status();
    return;
  }
  lists_[id] = *std::move(list);
  news_.insert(id);
}

void FriendService::Leave(uint32_t id) {
  lists_.erase(id);
  news_.erase(id);
}

void FriendService::Announce(uint32_t id, bool online) {
  const Membership* guild = guilds_.Of(id);
  const Player& player = copies_.PlayerOf(id);
  for (auto& [other, list] : lists_) {
    const auto listed = std::ranges::find(list, id, &protocol::Friend::id);
    if (listed == list.end()) {
      continue;
    }
    listed->set_online(online);
    news_.insert(other);
    const Membership* theirs = guilds_.Of(other);
    const bool mates =
        guild != nullptr && theirs != nullptr && guild->guild == theirs->guild;
    if (mates || player.unseen) {
      continue;
    }
    clients_.Notify(other, online ? Msg("$0 came online.", Name(player.name))
                                  : Msg("$0 went offline.", Name(player.name)));
  }
}

template <typename Change, typename Done>
void FriendService::Run(uint32_t id, Change change, Done done) {
  struct Changed {
    std::string name;
    List list;
  };
  storage_.Run(
      [world = world_, id,
       change = std::move(change)](Stores& stores) -> absl::StatusOr<Changed> {
        const absl::StatusOr<std::string> name = change(stores);
        if (!name.ok()) {
          return name.status();
        }
        absl::StatusOr<List> list = Read(stores, world, id);
        if (!list.ok()) {
          return list.status();
        }
        return Changed{.name = *name, .list = *std::move(list)};
      },
      [this, id, done = std::move(done)](absl::StatusOr<Changed> changed) {
        if (!clients_.Has(id)) {
          return;
        }
        if (!changed.ok()) {
          clients_.Refuse(id, changed.status());
          return;
        }
        lists_[id] = std::move(changed->list);
        news_.insert(id);
        done(changed->name);
      });
}

void FriendService::Act(uint32_t id, const protocol::FriendAction& action) {
  if (!clients_.Allow(id, Limit::kFriends)) {
    clients_.Refuse(id, Msg("You're doing that too fast."));
    return;
  }
  switch (action.action_case()) {
    case protocol::FriendAction::kAdd:
      Befriend(id, action.add());
      break;
    case protocol::FriendAction::kRemove:
      Unfriend(id, action.remove());
      break;
    case protocol::FriendAction::kLook:
      Run(
          id, [](Stores&) -> absl::StatusOr<std::string> { return ""; },
          [](const std::string&) {});
      break;
    case protocol::FriendAction::ACTION_NOT_SET:
      break;
  }
}

void FriendService::Befriend(uint32_t id, const std::string& name) {
  Run(
      id,
      [world = world_, id,
       name](Stores& stores) -> absl::StatusOr<std::string> {
        const absl::StatusOr<CharacterName> named =
            stores.players.Named(world, name);
        if (absl::IsNotFound(named.status())) {
          return Refusal(absl::StatusCode::kNotFound,
                         Msg("Nobody in $0 is called that.", Name(world)));
        }
        if (!named.ok()) {
          return named.status();
        }
        if (const absl::Status added = stores.friends.Add(id, named->id);
            !added.ok()) {
          return added;
        }
        return named->name;
      },
      [this, id](const std::string& added) {
        clients_.Notify(id,
                        Msg("$0 is on your friends list now.", Name(added)));
      });
}

void FriendService::Unfriend(uint32_t id, std::string_view name) {
  const auto list = lists_.find(id);
  if (list == lists_.end()) {
    return;
  }
  const auto listed =
      std::ranges::find(list->second, name, &protocol::Friend::name);
  if (listed == list->second.end()) {
    return;
  }
  Run(
      id,
      [id, other = listed->id(),
       name = listed->name()](Stores& stores) -> absl::StatusOr<std::string> {
        if (const absl::Status removed = stores.friends.Remove(id, other);
            !removed.ok()) {
          return removed;
        }
        return name;
      },
      [this, id](const std::string& removed) {
        clients_.Notify(id, Msg("$0 is off your friends list.", Name(removed)));
      });
}

void FriendService::SendNews() {
  ZoneScoped;
  for (const uint32_t id : std::exchange(news_, {})) {
    Show(id);
  }
}

void FriendService::Show(uint32_t id) {
  protocol::World news;
  protocol::Friends& shown = *news.mutable_friends();
  for (const protocol::Friend& listed : lists_[id]) {
    protocol::Friend& entry = *shown.add_friends();
    entry = listed;
    if (copies_.Of(listed.id()) == nullptr) {
      continue;
    }
    const Player& player = copies_.PlayerOf(listed.id());
    // A game master who hides is offline to the others.
    entry.set_online(!player.unseen);
    entry.set_level(static_cast<uint32_t>(LevelFor(player.experience).number));
    if (!player.unseen) {
      entry.set_land(static_cast<uint32_t>(player.land));
    }
  }
  clients_.Send(id, news);
}

}  // namespace nanommo
