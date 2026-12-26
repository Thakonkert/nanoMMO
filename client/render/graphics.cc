#include "client/render/graphics.h"

namespace nanommo {

Drawing DrawingOf(Quality quality) {
  switch (quality) {
    case Quality::kLow:
      return {.bloom = false,
              .shadows = false,
              .light_shafts = false,
              .soft_light = false,
              .reflections = false,
              .grass = GrassDetail::kLow,
              .sight = 180.0f};
    case Quality::kMedium:
      return {.light_shafts = false,
              .soft_light = false,
              .reflections = false,
              .grass = GrassDetail::kLow,
              .sight = 240.0f};
    case Quality::kHigh:
      break;
  }
  return {};
}

}  // namespace nanommo
