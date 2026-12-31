#include "client/render/graphics.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <optional>
#include <string>
#include <string_view>

namespace nanommo {

namespace {

// Of a GPU's name, in lower case.
constexpr std::string_view kSoftware[] = {"swiftshader", "llvmpipe", "softpipe",
                                          "software", "basic render"};
constexpr std::string_view kSmall[] = {
    "v3d",           "vc4",           "videocore",     "mali-4",
    "mali-t",        "mali-g31",      "mali-g51",      "mali-g52",
    "adreno (tm) 3", "adreno (tm) 4", "adreno (tm) 5", "powervr"};
constexpr std::string_view kIntegrated[] = {"intel", "radeon(tm) graphics",
                                            "radeon graphics"};

// Among the integrated.
constexpr std::string_view kFaster[] = {"arc(tm)", "intel arc"};

// Fast enough for each pixel of a dense screen in a page.
constexpr std::string_view kDense[] = {"apple m", "rtx", "radeon rx"};

template <typename Names>
bool HasOne(std::string_view gpu, const Names& names) {
  return std::ranges::any_of(names, [gpu](std::string_view name) {
    return gpu.find(name) != std::string_view::npos;
  });
}

float NearestResolution(float to) {
  return *std::ranges::min_element(
      kResolutions, {}, [to](float choice) { return std::abs(choice - to); });
}

}  // namespace

Drawing DrawingOf(const GraphicsSettings& graphics) {
  Drawing drawing;
  if (graphics.quality != Quality::kHigh) {
    drawing.light_shafts = false;
    drawing.soft_light = false;
    drawing.reflections = false;
    drawing.grass = GrassDetail::kLow;
    drawing.leaves = LeafDetail::kLow;
    drawing.sight = 240.0f;
  }
  if (graphics.quality == Quality::kLow) {
    drawing.bloom = false;
    drawing.shadows = false;
    drawing.leaves = LeafDetail::kNone;
    drawing.sight = 180.0f;
  }
  drawing.resolution = graphics.resolution;
  return drawing;
}

GraphicsSettings GraphicsFor(const Machine& machine) {
  std::string gpu = machine.gpu;
  std::ranges::transform(gpu, gpu.begin(), [](unsigned char letter) {
    return static_cast<char>(std::tolower(letter));
  });
  GraphicsSettings graphics{.by = GraphicsSettings::By::kClient};
  if (HasOne(gpu, kSoftware)) {
    graphics.quality = Quality::kLow;
    graphics.resolution = 0.5f;
    graphics.frame_rate = 30;
  } else if (HasOne(gpu, kSmall)) {
    graphics.quality = Quality::kLow;
    graphics.resolution = 0.6f;
    graphics.frame_rate = 30;
  } else if (machine.page && ((machine.memory > 0.0f && machine.memory <= 4) ||
                              (machine.cores > 0 && machine.cores <= 2))) {
    graphics.quality = Quality::kLow;
    graphics.resolution = 0.8f;
  } else if (machine.page || machine.touch ||
             (HasOne(gpu, kIntegrated) && !HasOne(gpu, kFaster))) {
    graphics.quality = Quality::kMedium;
  }
  graphics.density = machine.density;
  if (!HasOne(gpu, kDense)) {
    // Medium has some pixels to spare.
    const float spare = graphics.quality == Quality::kLow ? 1.0f : 1.4f;
    graphics.resolution = NearestResolution(std::min(
        graphics.resolution, graphics.resolution * spare / machine.density));
  }
  return graphics;
}

ScreenMotion MotionOf(const GraphicsSettings& graphics, bool less) {
  if (less) {
    return {.blows = 0.0f, .zoom = 0.0f, .lightning = 0.0f};
  }
  return {.blows = graphics.heavy_blows};
}

GraphicsSettings AtDensityOf(const Machine& machine,
                             const GraphicsSettings& graphics) {
  if (graphics.by == GraphicsSettings::By::kNobody ||
      graphics.density == machine.density) {
    return graphics;
  }
  GraphicsSettings changed = graphics;
  if (graphics.by == GraphicsSettings::By::kClient) {
    changed = GraphicsFor(machine);
    changed.heavy_blows = graphics.heavy_blows;
    changed.full_screen = graphics.full_screen;
  } else {
    changed.resolution = NearestResolution(graphics.resolution *
                                           graphics.density / machine.density);
    changed.density = machine.density;
  }
  return changed;
}

std::optional<GraphicsSettings> Lower(const GraphicsSettings& graphics) {
  GraphicsSettings lower = graphics;
  if (graphics.quality != Quality::kLow) {
    lower.quality =
        graphics.quality == Quality::kHigh ? Quality::kMedium : Quality::kLow;
  } else if (graphics.resolution > 0.75f) {
    lower.resolution = 0.7f;
  } else if (graphics.resolution > 0.55f) {
    lower.resolution = 0.5f;
  } else if (graphics.frame_rate > 30) {
    lower.frame_rate = 30;
  } else {
    return std::nullopt;
  }
  return lower;
}

bool SlowFrames::Take(float seconds, int frame_rate) {
  // Seconds.
  constexpr float kPause = 0.5f;
  constexpr float kStretch = 6.0f;
  // Of the frame rate.
  constexpr float kSlow = 0.7f;
  if (seconds > kPause) {
    Restart();
    return false;
  }
  passed_ += seconds;
  ++frames_;
  if (passed_ < kStretch) {
    return false;
  }
  const bool slow = static_cast<float>(frames_) / passed_ <
                    kSlow * static_cast<float>(frame_rate);
  Restart();
  return slow;
}

}  // namespace nanommo
