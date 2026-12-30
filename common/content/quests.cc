#include "common/content/quests.h"

#include <algorithm>
#include <cstdint>
#include <limits>
#include <map>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include "absl/status/status.h"
#include "absl/strings/str_cat.h"

#include "common/content/checks.h"
#include "common/content/text.h"

namespace nanommo {

namespace {

constexpr int kMostSteps = std::numeric_limits<uint32_t>::digits;
constexpr float kNear = 6.0f;

absl::Status CheckVisits(const quests::Quest& quest) {
  for (const quests::Visit& visit : quest.visit()) {
    if (visit.land().empty() || visit.where().empty()) {
      return absl::InvalidArgumentError(
          absl::StrCat("the ", quest.name(), " has a place to visit at ",
                       visit.x(), ", ", visit.z(), " without a land or where"));
    }
    if (visit.radius() < 0.0f) {
      return absl::InvalidArgumentError(
          absl::StrCat("the ", quest.name(), " has a radius of ",
                       visit.radius(), " m for ", visit.where()));
    }
  }
  return absl::OkStatus();
}

absl::Status CheckPages(const quests::Quest& quest) {
  std::set<uint32_t> asked;
  for (const quests::Meet& meet : quest.meet()) {
    if (!asked.insert(meet.npc()).second) {
      return absl::InvalidArgumentError(absl::StrCat(
          "the ", quest.name(), " asks for NPC ", meet.npc(), " twice"));
    }
    if (meet.text().empty()) {
      return absl::InvalidArgumentError(absl::StrCat(
          "the ", quest.name(), " has no text for NPC ", meet.npc()));
    }
    for (const std::string& page : meet.text()) {
      if (page.empty() || page.size() > kMostPage) {
        return absl::InvalidArgumentError(absl::StrCat(
            "the ", quest.name(), " has a page of ", page.size(),
            " bytes for NPC ", meet.npc(), ", which takes 1 to ", kMostPage));
      }
    }
  }
  return absl::OkStatus();
}

absl::Status CheckGoal(const quests::Quest& quest) {
  const int goals = (quest.kill().count() > 0 ? 1 : 0) +
                    (quest.meet().empty() ? 0 : 1) +
                    (quest.visit().empty() ? 0 : 1);
  if (goals != 1) {
    return absl::InvalidArgumentError(
        absl::StrCat("the ", quest.name(), " has ", goals,
                     " goals, where it takes one of kill, meet and visit"));
  }
  if (std::max(quest.meet_size(), quest.visit_size()) > kMostSteps) {
    return absl::InvalidArgumentError(
        absl::StrCat("the ", quest.name(), " asks for more than ", kMostSteps,
                     " people or places"));
  }
  if (const absl::Status pages = CheckPages(quest); !pages.ok()) {
    return pages;
  }
  return CheckVisits(quest);
}

uint32_t StepsOf(const quests::Quest& quest) {
  return static_cast<uint32_t>(quest.meet_size() + quest.visit_size());
}

}  // namespace

absl::StatusOr<std::map<uint32_t, quests::Quest>> ParseQuests(
    std::string_view text) {
  quests::Quests file;
  const absl::Status parsed = ParseText(text, file);
  if (!parsed.ok()) {
    return parsed;
  }
  absl::StatusOr<std::map<uint32_t, quests::Quest>> by_id = ById(file.quests());
  if (!by_id.ok()) {
    return by_id.status();
  }
  // proto3 reads a missing field as 0.
  for (const auto& [id, quest] : *by_id) {
    if (quest.giver() == 0) {
      return absl::InvalidArgumentError(
          absl::StrCat("the ", quest.name(), " has no giver"));
    }
    if (const absl::Status goal = CheckGoal(quest); !goal.ok()) {
      return goal;
    }
    for (const quests::Prize& prize : quest.prizes()) {
      if (prize.count() == 0) {
        return absl::InvalidArgumentError(absl::StrCat(
            "the ", quest.name(), " gives none of item ", prize.item()));
      }
    }
  }
  return by_id;
}

float RadiusOf(const quests::Visit& visit) {
  return visit.radius() > 0.0f ? visit.radius() : kNear;
}

uint32_t GoalOf(const quests::Quest& quest) {
  return quest.kill().count() > 0 ? quest.kill().count() : StepsOf(quest);
}

uint32_t ReachedOf(const quests::Quest& quest, uint32_t saved) {
  if (quest.kill().count() > 0) {
    return std::min(saved, quest.kill().count());
  }
  uint32_t reached = 0;
  for (uint32_t i = 0; i < StepsOf(quest); ++i) {
    reached += saved >> i & 1u;
  }
  return reached;
}

bool Finished(const quests::Quest& quest, uint32_t saved) {
  return ReachedOf(quest, saved) >= GoalOf(quest);
}

std::vector<int> Waiting(const quests::Quest& quest, uint32_t saved) {
  std::vector<int> waiting;
  uint32_t stage = std::numeric_limits<uint32_t>::max();
  for (int i = 0; i < quest.meet_size(); ++i) {
    if ((saved >> i & 1u) != 0 || quest.meet(i).stage() > stage) {
      continue;
    }
    if (quest.meet(i).stage() < stage) {
      stage = quest.meet(i).stage();
      waiting.clear();
    }
    waiting.push_back(i);
  }
  return waiting;
}

std::vector<int> Unvisited(const quests::Quest& quest, uint32_t saved) {
  std::vector<int> left;
  for (int i = 0; i < quest.visit_size(); ++i) {
    if ((saved >> i & 1u) == 0) {
      left.push_back(i);
    }
  }
  return left;
}

bool TakesPlaceIn(const quests::Quest& quest, std::string_view land) {
  return quest.land().empty() || quest.land() == land;
}

bool Meets(const std::set<std::string>& flags,
           const google::protobuf::RepeatedPtrField<std::string>& needs,
           const google::protobuf::RepeatedPtrField<std::string>& unless) {
  const auto has = [&flags](const std::string& flag) {
    return flags.contains(flag);
  };
  return std::ranges::all_of(needs, has) && std::ranges::none_of(unless, has);
}

}  // namespace nanommo
