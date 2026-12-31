#include "common/terrain/groves.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numeric>
#include <span>
#include <vector>

#include "absl/log/check.h"

#include "common/terrain/noise.h"
#include "common/terrain/place.h"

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

float StandRoll(uint32_t seed, LocalPlace at) {
  constexpr float kStand = 26.0f;
  constexpr uint32_t kDice = 1100;
  const auto i = static_cast<int32_t>(std::floor(at.x / kStand));
  const auto j = static_cast<int32_t>(std::floor(at.z / kStand));
  int32_t across = i;
  int32_t along = j;
  float nearest = std::numeric_limits<float>::max();
  for (int32_t v = j - 1; v <= j + 1; ++v) {
    for (int32_t u = i - 1; u <= i + 1; ++u) {
      const auto middle = [&](int32_t square, uint32_t die) {
        return kStand * (static_cast<float>(square) +
                         Fraction(Hash(seed + kDice + die, u, v)));
      };
      const float x = middle(u, 0) - at.x;
      const float z = middle(v, 1) - at.z;
      if (x * x + z * z < nearest) {
        nearest = x * x + z * z;
        across = u;
        along = v;
      }
    }
  }
  // The plastic number's sequence in two directions, which spreads the rolls
  // evenly over few stands.
  return Fraction(Hash(seed + kDice + 2, 0, 0) +
                  0xC13FA9A9u * static_cast<uint32_t>(across) +
                  0x91E10DA5u * static_cast<uint32_t>(along));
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
