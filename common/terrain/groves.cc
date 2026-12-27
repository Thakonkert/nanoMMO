#include "common/terrain/groves.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <numeric>
#include <span>
#include <vector>

#include "absl/log/check.h"

namespace nanommo {

int PickWild(const std::vector<uint32_t>& weights, float roll) {
  const uint32_t sum = std::accumulate(weights.begin(), weights.end(), 0u);
  float left = roll * static_cast<float>(sum);
  for (std::size_t k = 0; k < weights.size(); ++k) {
    left -= static_cast<float>(weights[k]);
    if (left < 0.0f) {
      return static_cast<int>(k);
    }
  }
  return static_cast<int>(weights.size()) - 1;
}

GroveMix MixAt(std::span<const Grove> groves, float at) {
  CHECK_GE(groves.size(), 2) << "MixAt() needs a grove for each of two lands";
  std::size_t north = 0;
  while (north + 2 < groves.size() && at >= groves[north + 1].at) {
    ++north;
  }
  const Grove& from = groves[north];
  const Grove& to = groves[north + 1];
  const float past = std::clamp((at - from.at) / (to.at - from.at), 0.0f, 1.0f);
  const float mine = (1.0f - past) * from.trees.share;
  const float next = past * to.trees.share;
  const float share = mine + next;
  return {.share = share,
          .next = share > 0.0f ? next / share : 0.0f,
          .north = static_cast<int>(north)};
}

}  // namespace nanommo
