#include "server/world/parties.h"

#include <algorithm>
#include <cstdint>
#include <set>
#include <span>
#include <vector>

#include "common/protocol/messages.h"

namespace nanommo {

uint32_t Parties::Of(uint32_t player) const {
  const auto party = of_.find(player);
  return party != of_.end() ? party->second : 0;
}

uint32_t Parties::InvitedBy(uint32_t player) const {
  const auto invitation = invitations_.find(player);
  return invitation != invitations_.end() ? invitation->second.from : 0;
}

uint32_t Parties::Start(uint32_t leader) {
  const uint32_t party = next_++;
  parties_[party].members.push_back(leader);
  of_[leader] = party;
  return party;
}

bool Parties::Join(uint32_t party, uint32_t player, bool lead) {
  std::vector<uint32_t>& members = parties_.at(party).members;
  if (members.size() >= kMaxParty) {
    return false;
  }
  members.insert(lead ? members.begin() : members.end(), player);
  of_[player] = party;
  invitations_.erase(player);
  return true;
}

absl::Status Parties::Invite(uint32_t from, uint32_t to, Time now) {
  if (from == to) {
    return Refusal(absl::StatusCode::kInvalidArgument,
                   Msg("You can't invite yourself."));
  }
  if (const uint32_t party = Of(from); party != 0) {
    const std::vector<uint32_t>& members = parties_.at(party).members;
    if (members.front() != from) {
      return Refusal(absl::StatusCode::kFailedPrecondition,
                     Msg("Your party's leader does the inviting."));
    }
    if (members.size() >= kMaxParty) {
      return Refusal(absl::StatusCode::kFailedPrecondition,
                     Msg("Your party is full."));
    }
  }
  invitations_[to] = {.from = from, .until = now + kPartyInvitation};
  return absl::OkStatus();
}

absl::StatusOr<uint32_t> Parties::Accept(uint32_t player, Time now) {
  const auto invitation = invitations_.find(player);
  if (invitation == invitations_.end() || invitation->second.until < now) {
    return Refusal(absl::StatusCode::kNotFound,
                   Msg("Nobody's asked you, or it's run out."));
  }
  if (Of(player) != 0) {
    return Refusal(absl::StatusCode::kFailedPrecondition,
                   Msg("You're in a party already."));
  }
  const uint32_t from = invitation->second.from;
  invitations_.erase(invitation);
  uint32_t party = Of(from);
  // The inviter has joined someone else's party since.
  if (party != 0 && parties_.at(party).members.front() != from) {
    return Refusal(absl::StatusCode::kNotFound,
                   Msg("Nobody's asked you, or it's run out."));
  }
  if (party == 0) {
    party = Start(from);
  }
  if (!Join(party, player, false)) {
    return Refusal(absl::StatusCode::kFailedPrecondition,
                   Msg("That party is full."));
  }
  return party;
}

uint32_t Parties::Decline(uint32_t player) {
  const uint32_t from = InvitedBy(player);
  invitations_.erase(player);
  return from;
}

void Parties::Share(uint32_t dungeon, std::span<const uint32_t> players) {
  const auto with = std::ranges::find_if(
      players, [this](uint32_t player) { return Of(player) != 0; });
  uint32_t party = with != players.end() ? Of(*with) : 0;
  std::vector<uint32_t> alone;
  for (const uint32_t player : players) {
    const auto out = out_.find(player);
    if (Of(player) == 0 && (out == out_.end() || out->second != dungeon)) {
      alone.push_back(player);
    }
  }
  if (party == 0 && alone.size() < 2) {
    return;
  }
  for (const uint32_t player : alone) {
    if (party == 0) {
      party = Start(player);
    } else if (!Join(party, player, false)) {
      return;
    }
    shared_[player] = dungeon;
  }
}

void Parties::StayOut(uint32_t player, uint32_t dungeon) {
  out_[player] = dungeon;
}

std::vector<uint32_t> Parties::Finished(const std::set<uint32_t>& open) {
  std::erase_if(out_,
                [&](const auto& out) { return !open.contains(out.second); });
  std::vector<uint32_t> finished;
  for (const auto& [player, dungeon] : shared_) {
    if (!open.contains(dungeon)) {
      finished.push_back(player);
    }
  }
  return finished;
}

uint32_t Parties::Leave(uint32_t player) {
  shared_.erase(player);
  const auto found = of_.find(player);
  if (found == of_.end()) {
    return 0;
  }
  const uint32_t party = found->second;
  of_.erase(found);
  std::vector<uint32_t>& members = parties_.at(party).members;
  std::erase(members, player);
  if (members.empty() || (members.size() == 1 && party != kept_)) {
    for (const uint32_t member : members) {
      of_.erase(member);
      shared_.erase(member);
    }
    parties_.erase(party);
  }
  return party;
}

std::vector<uint32_t> Parties::Forget(uint32_t player) {
  invitations_.erase(player);
  out_.erase(player);
  std::vector<uint32_t> asked;
  for (const auto& [to, invitation] : invitations_) {
    if (invitation.from == player) {
      asked.push_back(to);
    }
  }
  for (const uint32_t to : asked) {
    invitations_.erase(to);
  }
  return asked;
}

std::vector<uint32_t> Parties::Expire(Time now) {
  std::vector<uint32_t> expired;
  for (const auto& [to, invitation] : invitations_) {
    if (invitation.until < now) {
      expired.push_back(to);
    }
  }
  for (const uint32_t to : expired) {
    invitations_.erase(to);
  }
  return expired;
}

}  // namespace nanommo
