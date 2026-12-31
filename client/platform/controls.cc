#include "client/platform/controls.h"

#include <array>
#include <cstddef>

#include "client/platform/double_tap.h"

namespace nanommo {

void StayingKeys::Update(const std::array<bool, DoubleTap::kKeys>& walk,
                         bool run, const ControlSettings& settings) {
  if (!settings.run_stays) {
    runs_ = run;
  } else if (run && !run_down_) {
    runs_ = !runs_;
  }
  run_down_ = run;
  if (!settings.walk_stays) {
    walks_ = false;
  }
  // The first key walks ahead.
  for (std::size_t key = 0; key < walk.size(); ++key) {
    if (settings.walk_stays && walk[key] && !walk_down_[key]) {
      walks_ = !walks_ && key == 0;
    }
  }
  walk_down_ = walk;
}

}  // namespace nanommo
