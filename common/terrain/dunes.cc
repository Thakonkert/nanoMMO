#include "common/terrain/dunes.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "common/terrain/noise.h"
#include "common/terrain/place.h"

namespace nanommo {

float DuneHeight(uint32_t seed, const Dunes& dunes, LocalPlace at) {
  const auto [x, z] = at;
  constexpr float kWindward = 0.66f;
  // Of the height, over which the crest is rounded for the grid.
  constexpr float kRound = 0.25f;
  const float cosine = SineOfTurn(dunes.turn + 0.25f);
  const float sine = SineOfTurn(dunes.turn);
  const float with = (x * cosine + z * sine) / dunes.apart;
  const float across = (z * cosine - x * sine) / dunes.apart;
  // The crests wind along the rows.
  const float rows =
      with + 0.55f * Fractal(seed + 410, across / 2.2f, with / 5.0f, 2);
  const float row = std::floor(rows);
  const float along = rows - row;
  // Of the row alone, as the height is 0 where one ends and the next begins.
  // Low places are the ways through.
  const float size = std::clamp(
      0.72f + 0.7f * Noise(seed + 411, across / 1.9f, 7.3f * row), 0.1f, 1.0f);
  const float side = along / kWindward;
  const float windward = side * side * (1.6f - 0.6f * side);
  const float lee = (1.0f - along) / (1.0f - kWindward);
  const float near = std::max(kRound - std::abs(windward - lee), 0.0f) / kRound;
  return dunes.height * size *
         (std::min(windward, lee) - kRound * near * near / 4.0f);
}

}  // namespace nanommo
