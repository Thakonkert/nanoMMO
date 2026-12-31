#include "client/sound/ducking.h"

#include <algorithm>
#include <cmath>

namespace nanommo {

void Ducking::Update(float seconds, float tune) {
  const float wanted = std::clamp(tune / kFull, 0.0f, 1.0f);
  down_ = std::clamp(wanted, down_ - seconds / kUp, down_ + seconds / kDown);
}

float Ducking::music() const { return std::pow(kLowest, down_); }

}  // namespace nanommo
