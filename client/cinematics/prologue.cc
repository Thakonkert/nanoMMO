#include "client/cinematics/prologue.h"

#include <algorithm>
#include <iterator>

namespace nanommo {

namespace {

int FirstWithYou(const cinematics::Cinematic& cinematic) {
  const auto first =
      std::ranges::find_if(cinematic.shots(), [](const cinema::Shot& shot) {
        return std::ranges::any_of(shot.players(), &cinema::Player::you);
      });
  return static_cast<int>(std::distance(cinematic.shots().begin(), first));
}

}  // namespace

cinematics::Cinematic PrologueOf(cinematics::Cinematic cinematic) {
  const int first = FirstWithYou(cinematic);
  cinematic.mutable_shots()->DeleteSubrange(first,
                                            cinematic.shots_size() - first);
  return cinematic;
}

cinematics::Cinematic ArrivalOf(cinematics::Cinematic cinematic) {
  cinematic.mutable_shots()->DeleteSubrange(0, FirstWithYou(cinematic));
  return cinematic;
}

bool PrologueDue(const Args& args, const Settings& settings, bool crashed) {
  return !args.view && !args.watch && !args.offline && !crashed &&
         !settings.prologue_seen && settings.servers.last.empty() &&
         settings.graphics.quality != Quality::kLow;
}

}  // namespace nanommo
