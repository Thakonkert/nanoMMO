#include "common/content/cinematics.h"

#include <cstdint>
#include <map>
#include <string>
#include <string_view>

#include "absl/status/status.h"
#include "absl/strings/str_cat.h"

#include "common/content/checks.h"
#include "common/content/film.h"
#include "common/content/text.h"

namespace nanommo {

namespace {

absl::Status Complete(cinematics::Cinematic& cinematic) {
  if (cinematic.land().empty() || cinematic.shots().empty()) {
    return absl::InvalidArgumentError("it has no land or no shots");
  }
  if (cinematic.starts_case() == cinematics::Cinematic::STARTS_NOT_SET) {
    return absl::InvalidArgumentError("nothing starts it");
  }
  int number = 0;
  for (cinema::Shot& shot : *cinematic.mutable_shots()) {
    ++number;
    if (shot.id().empty()) {
      shot.set_id(absl::StrCat("shot ", number));
    }
    shot.set_land(cinematic.land());
    if (const absl::Status camera = cinema::CheckCamera(shot); !camera.ok()) {
      return camera;
    }
    if (const absl::Status times = cinema::SetTimes(shot); !times.ok()) {
      return times;
    }
  }
  if (const float length = LengthOf(cinematic); length > kLongestCinematic) {
    return absl::InvalidArgumentError(
        absl::StrCat("it takes ", length, " s, where ", kLongestCinematic,
                     " s are the most"));
  }
  return absl::OkStatus();
}

}  // namespace

absl::StatusOr<CinematicTable> ParseCinematics(std::string_view text) {
  cinematics::Cinematics file;
  if (const absl::Status parsed = ParseText(text, file); !parsed.ok()) {
    return parsed;
  }
  absl::StatusOr<CinematicTable> by_id = ById(file.cinematics());
  if (!by_id.ok()) {
    return by_id.status();
  }
  for (auto& [id, cinematic] : *by_id) {
    if (const absl::Status complete = Complete(cinematic); !complete.ok()) {
      return absl::InvalidArgumentError(absl::StrCat(
          "in the cinematic \"", cinematic.name(), "\", ", complete.message()));
    }
  }
  return by_id;
}

float LengthOf(const cinematics::Cinematic& cinematic) {
  float seconds = 0.0f;
  for (const cinema::Shot& shot : cinematic.shots()) {
    seconds += shot.seconds();
  }
  return seconds;
}

std::string WatchedFlag(uint32_t cinematic) {
  return absl::StrCat("watched_", cinematic);
}

bool StartsFor(const cinematics::Cinematic& cinematic,
               const std::map<uint32_t, quests::Quest>& quests,
               const QuestProgress& progress) {
  if (progress.flags.contains(WatchedFlag(cinematic.id()))) {
    return false;
  }
  switch (cinematic.starts_case()) {
    case cinematics::Cinematic::kNewCharacter:
      return progress.level == 1 && progress.done.empty();
    case cinematics::Cinematic::kTaken:
      return progress.on.contains(cinematic.taken());
    case cinematics::Cinematic::kReached: {
      const auto quest = quests.find(cinematic.reached());
      const auto on = progress.on.find(cinematic.reached());
      return quest != quests.end() && on != progress.on.end() &&
             Finished(quest->second, on->second);
    }
    case cinematics::Cinematic::kDone:
      return progress.done.contains(cinematic.done());
    case cinematics::Cinematic::STARTS_NOT_SET:
      return false;
  }
  return false;
}

}  // namespace nanommo
