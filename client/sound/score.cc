#include "client/sound/score.h"

#include <algorithm>

namespace nanommo {

void Score::Update(float seconds, bool wanted, bool loaded) {
  const float step = seconds / kFades;
  song_ = std::clamp(song_ + (wanted && loaded ? step : -step), 0.0f, 1.0f);
}

}  // namespace nanommo
