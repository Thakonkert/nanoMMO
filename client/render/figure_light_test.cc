#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdlib>
#include <memory>
#include <ostream>
#include <string>
#include <vector>

#include <raylib.h>
#include "absl/status/statusor.h"
#include "gtest/gtest.h"

#include "client/figures/animator.h"
#include "client/platform/window.h"
#include "client/render/offscreen.h"
#include "client/render/renderer.h"
#include "common/content/content.h"
#include "common/content/world.h"
#include "common/protocol/nanommo.pb.h"
#include "common/terrain/lands.h"
#include "common/terrain/terrain.h"

namespace {

struct Spot {
  std::string land;
  float x;
  float z;
};

void PrintTo(const Spot& spot, std::ostream* out) { *out << spot.land; }

float Luma(Color pixel) {
  return 0.299f * static_cast<float>(pixel.r) +
         0.587f * static_cast<float>(pixel.g) +
         0.114f * static_cast<float>(pixel.b);
}

int Apart(Color a, Color b) {
  return std::abs(a.r - b.r) + std::abs(a.g - b.g) + std::abs(a.b - b.b);
}

class FigureLight : public testing::TestWithParam<Spot> {
 protected:
  static constexpr int kWide = 160;
  static constexpr int kTall = 120;

  FigureLight()
      : window_(nanommo::Window::Create("test", kWide, kTall,
                                        nanommo::Window::Visibility::kHidden)),
        content_(*nanommo::ReadContent(NANOMMO_CONTENT)),
        target_(kWide, kTall) {}

  std::vector<Color> Draw(nanommo::Renderer& renderer) {
    target_.Render(renderer);
    std::vector<Color> pixels;
    pixels.reserve(static_cast<std::size_t>(kWide) * kTall);
    Image image = LoadImageFromTexture(target_.texture());
    for (int y = 0; y < kTall; ++y) {
      for (int x = 0; x < kWide; ++x) {
        pixels.push_back(GetImageColor(image, x, y));
      }
    }
    UnloadImage(image);
    return pixels;
  }

  absl::StatusOr<std::unique_ptr<nanommo::Window>> window_;
  nanommo::Content content_;
  nanommo::Offscreen target_;
};

TEST_P(FigureLight, FiguresKeepToTheLightOfTheirLand) {
  const auto [name, x, z] = GetParam();
  const int land = nanommo::LandNamed(name);
  const nanommo::Terrain terrain(1 + nanommo::Lands()[land].seed,
                                 nanommo::ShapeOf(content_.world, land));
  const float ground = terrain.Height(x, z);
  nanommo::Renderer renderer(content_);
  renderer.set_terrain(terrain, land);
  nanommo::Figure player;
  player.id = 1;
  player.position = {x, ground, z};
  for (const uint32_t item : content_.factions.at(2).uniform()) {
    player.wearing.push_back(item);
  }
  const auto drawn = [&](float day, float side) {
    renderer.set_camera({.position = {x, ground + 1.9f, z + 4.0f * side},
                         .target = {x, ground + 1.0f, z},
                         .up = {0.0f, 1.0f, 0.0f},
                         .fovy = 50.0f,
                         .projection = CAMERA_PERSPECTIVE});
    nanommo::protocol::Sky sky;
    sky.set_day(day);
    renderer.set_sky(sky, {});
    renderer.Animate(0.05f);
    return Draw(renderer);
  };
  constexpr std::array kDays = {0.5f, 0.95f};
  constexpr std::array kSides = {-1.0f, 1.0f};
  std::vector<std::vector<Color>> empty;
  for (const float day : kDays) {
    for (const float side : kSides) {
      drawn(day, side);
      empty.push_back(drawn(day, side));
    }
  }
  renderer.set_figures({player});
  for (std::size_t i = 0; i < kDays.size(); ++i) {
    float shares = 0.0f;
    for (std::size_t j = 0; j < kSides.size(); ++j) {
      const std::vector<Color>& land_alone = empty[i * kSides.size() + j];
      drawn(kDays[i], kSides[j]);
      const std::vector<Color> stood = drawn(kDays[i], kSides[j]);
      float land_luma = 0.0f;
      float figure_luma = 0.0f;
      int covered = 0;
      for (std::size_t k = 0; k < stood.size(); ++k) {
        land_luma += Luma(land_alone[k]) / static_cast<float>(stood.size());
        if (Apart(stood[k], land_alone[k]) > 9) {
          figure_luma += Luma(stood[k]);
          ++covered;
        }
      }
      ASSERT_GT(covered, 200) << name << " at " << kDays[i];
      shares += 0.5f * figure_luma / static_cast<float>(covered) /
                std::max(land_luma, 1.0f);
    }
    EXPECT_GT(shares, 0.5f) << name << " at " << kDays[i];
    EXPECT_LT(shares, 2.0f) << name << " at " << kDays[i];
  }
}

INSTANTIATE_TEST_SUITE_P(Lands, FigureLight,
                         testing::Values(Spot{"Meadows", 60.0f, 95.0f},
                                         Spot{"Ashlands", 0.0f, 40.0f},
                                         Spot{"Crypt", 0.0f, -68.0f},
                                         Spot{"Campus Martius", 0.0f, 22.0f},
                                         Spot{"Candlemere", -40.0f, 40.0f}),
                         [](const testing::TestParamInfo<Spot>& spot) {
                           std::string name = spot.param.land;
                           std::erase(name, ' ');
                           return name;
                         });

}  // namespace
