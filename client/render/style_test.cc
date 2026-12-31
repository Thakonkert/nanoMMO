#include "client/render/style.h"

#include <array>
#include <cstddef>
#include <memory>
#include <set>
#include <tuple>
#include <vector>

#include <raylib.h>
#include "absl/status/statusor.h"
#include "gtest/gtest.h"

#include "client/platform/window.h"
#include "client/render/graphics.h"
#include "client/render/postprocess.h"
#include "client/render/renderer.h"
#include "client/scenery/atmosphere.h"
#include "common/content/world.h"
#include "common/terrain/terrain.h"

TEST(Style, TheInksOfAPrintAreGrayerAndDarkerUnderACeilingOfCloud) {
  nanommo::Atmosphere clear;
  clear.inks[static_cast<std::size_t>(nanommo::Ink::kAccent)] = {0.9f, 0.3f,
                                                                 0.2f};
  nanommo::Atmosphere clouded = clear;
  clouded.overcast = 1.0f;

  const std::array<float, 3> bright =
      nanommo::InkOf(clear, nanommo::Ink::kAccent);
  const std::array<float, 3> dull =
      nanommo::InkOf(clouded, nanommo::Ink::kAccent);

  EXPECT_EQ(bright, (std::array<float, 3>{0.9f, 0.3f, 0.2f}));
  EXPECT_LT(dull[0] - dull[2], 0.7f * (bright[0] - bright[2]));
  EXPECT_LT(dull[0] + dull[1] + dull[2], bright[0] + bright[1] + bright[2]);
  EXPECT_GT(dull[0], dull[2]);
}

TEST(Style, TheInksOfAPrintAreDarkerAndBluerInAStormByDay) {
  nanommo::Atmosphere rain;
  rain.overcast = 1.0f;
  rain.gloom = 0.5f;
  rain.inks[static_cast<std::size_t>(nanommo::Ink::kPaper)] = {0.9f, 0.9f,
                                                               0.9f};
  nanommo::Atmosphere storm = rain;
  storm.gloom = 1.0f;
  nanommo::Atmosphere night = rain;
  night.moon = 1.0f;
  nanommo::Atmosphere stormy_night = storm;
  stormy_night.moon = 1.0f;

  const auto paper = [](const nanommo::Atmosphere& a) {
    return nanommo::InkOf(a, nanommo::Ink::kPaper);
  };

  EXPECT_LT(paper(storm)[1], 0.95f * paper(rain)[1]);
  EXPECT_GT(paper(storm)[2] / paper(storm)[0],
            1.05f * paper(rain)[2] / paper(rain)[0]);
  EXPECT_EQ(paper(stormy_night), paper(night));
}

TEST(Style, TheAirOfAPrintFadesToItsPaperAndALandWithoutInksIsLeftAlone) {
  nanommo::Atmosphere air = {.sky = {0.6f, 0.77f, 0.92f}};
  air.inks[static_cast<std::size_t>(nanommo::Ink::kPaper)] = {0.96f, 0.92f,
                                                              0.81f};
  air.inked = 1.0f;

  const nanommo::Atmosphere printed = nanommo::StyledAir(air);
  nanommo::Atmosphere bare = air;
  bare.inked = 0.0f;

  EXPECT_GT(printed.sky[0], air.sky[0] + 0.15f);
  EXPECT_LT(printed.sky[2], air.sky[2] - 0.1f);
  EXPECT_EQ(nanommo::StyledAir(bare).sky, air.sky);
}

TEST(Style, TheShadeOfFlatColorIsBluerThanItsLightAndNotMuchDarker) {
  const nanommo::Atmosphere noon = {.sunlight = {1.0f, 0.95f, 0.8f},
                                    .ambient = {0.4f, 0.4f, 0.4f},
                                    .zenith = {0.2f, 0.4f, 0.8f}};

  const nanommo::StyleLight lights = nanommo::LightOf(noon);

  EXPECT_GT(lights.shade[2] / lights.shade[0],
            1.2f * lights.light[2] / lights.light[0]);
  const auto luma = [](const std::array<float, 3>& color) {
    return 0.299f * color[0] + 0.587f * color[1] + 0.114f * color[2];
  };
  EXPECT_GT(luma(lights.shade), 0.6f * luma(lights.light));
  EXPECT_LT(luma(lights.shade), 0.8f * luma(lights.light));
  for (int i = 0; i < 3; ++i) {
    EXPECT_FLOAT_EQ(lights.light[i],
                    nanommo::kStyle.sun * noon.sunlight[i] + noon.ambient[i]);
    EXPECT_GE(lights.full[i], lights.light[i]);
  }
}

TEST(Style, StoneIsSlateUnderAHighSunAndTakesTheShadowInkAtOtherHours) {
  const std::array<float, 3> violet = {0.38f, 0.28f, 0.64f};
  nanommo::Atmosphere noon = {.sun = {0.3f, 0.9f, 0.2f}};
  noon.inks[static_cast<std::size_t>(nanommo::Ink::kShadow)] = violet;
  nanommo::Atmosphere sunset = noon;
  sunset.sun = {0.98f, 0.1f, 0.1f};
  nanommo::Atmosphere night = noon;
  night.moon = 1.0f;

  const std::array<float, 3> slate = nanommo::StoneInk(noon);

  EXPECT_LT(slate[2], 1.25f * slate[1]);
  EXPECT_LT(slate[0], 1.1f * slate[1]);
  EXPECT_EQ(nanommo::StoneInk(sunset), violet);
  EXPECT_EQ(nanommo::StoneInk(night), violet);
}

TEST(Style, TheShadeOfFlatColorIsLessVioletUnderAHighSun) {
  const nanommo::Atmosphere low = {.sun = {1.0f, 0.1f, 0.0f},
                                   .sunlight = {1.0f, 0.95f, 0.8f},
                                   .ambient = {0.4f, 0.4f, 0.4f},
                                   .zenith = {0.2f, 0.4f, 0.8f}};
  nanommo::Atmosphere high = low;
  high.sun = {0.0f, 1.0f, 0.0f};

  const nanommo::StyleLight evening = nanommo::LightOf(low);
  const nanommo::StyleLight noon = nanommo::LightOf(high);

  EXPECT_LT(noon.shade[2] / noon.shade[1],
            0.85f * evening.shade[2] / evening.shade[1]);
  EXPECT_GT(noon.shade[2] / noon.shade[0], noon.light[2] / noon.light[0]);
  EXPECT_EQ(noon.light, evening.light);
}

TEST(Style, UnderACeilingOfCloudTheShadeOfFlatColorIsCloseToItsLight) {
  const nanommo::Atmosphere storm = {.sunlight = {0.15f, 0.14f, 0.11f},
                                     .ambient = {0.64f, 0.67f, 0.74f},
                                     .zenith = {0.52f, 0.56f, 0.62f}};

  const nanommo::StyleLight lights = nanommo::LightOf(storm);

  for (int i = 0; i < 3; ++i) {
    EXPECT_GT(lights.shade[i], 0.85f * lights.light[i]);
    EXPECT_LT(lights.shade[i], 1.05f * lights.light[i]);
  }
}

TEST(Style, UnderAMoonTheLightOfFlatColorIsDimmerAndLessBlue) {
  const nanommo::Atmosphere night = {.sunlight = {0.24f, 0.29f, 0.44f},
                                     .ambient = {0.11f, 0.13f, 0.22f},
                                     .zenith = {0.01f, 0.02f, 0.05f}};

  const nanommo::StyleLight lights = nanommo::LightOf(night);

  const float red = nanommo::kStyle.sun * night.sunlight[0] + night.ambient[0];
  const float blue = nanommo::kStyle.sun * night.sunlight[2] + night.ambient[2];
  EXPECT_LT(lights.light[2], 0.85f * blue);
  EXPECT_LT(lights.light[2] / lights.light[0], 0.8f * blue / red);
  EXPECT_GT(lights.light[2], lights.light[0]);
}

namespace {

using Frame = std::vector<std::tuple<int, int, int>>;

class Looks : public testing::Test {
 protected:
  static constexpr int kSide = 128;

  Looks()
      : window_(nanommo::Window::Create("test", kSide, kSide,
                                        nanommo::Window::Visibility::kHidden)),
        target_(LoadRenderTexture(kSide, kSide)) {
    content_.world = *nanommo::ReadWorld(NANOMMO_CONTENT);
    renderer_ = std::make_unique<nanommo::Renderer>(content_);
    post_ = std::make_unique<nanommo::PostProcess>();
    renderer_->set_terrain(
        nanommo::Terrain(1, nanommo::PlainShape(content_.world)), 0);
    renderer_->set_cubes({{.position = {0.0f, 1.0f, 7.0f},
                           .size = {2.0f, 2.0f, 2.0f},
                           .color = Color{200, 60, 40, 255}}});
    renderer_->set_camera({.position = {0.0f, 6.0f, 0.0f},
                           .target = {0.0f, 0.0f, 9.0f},
                           .up = {0.0f, 1.0f, 0.0f},
                           .fovy = 50.0f,
                           .projection = CAMERA_PERSPECTIVE});
  }

  ~Looks() override { UnloadRenderTexture(target_); }

  Frame Draw(nanommo::Quality quality) {
    const nanommo::Drawing drawing = nanommo::DrawingOf({.quality = quality});
    renderer_->set_grass(drawing.grass);
    renderer_->set_leaves(drawing.leaves);
    post_->Begin(drawing, kSide, kSide);
    post_->set_sun(renderer_->camera(), renderer_->atmosphere());
    post_->set_wires(renderer_->wires());
    renderer_->Draw();
    post_->End();
    post_->DrawOnto(target_);
    Image image = LoadImageFromTexture(target_.texture);
    Frame frame;
    for (int y = 0; y < kSide; ++y) {
      for (int x = 0; x < kSide; ++x) {
        const Color color = GetImageColor(image, x, y);
        frame.emplace_back(color.r, color.g, color.b);
      }
    }
    UnloadImage(image);
    return frame;
  }

  static int Colors(const Frame& frame) {
    return static_cast<int>(std::set(frame.begin(), frame.end()).size());
  }

  absl::StatusOr<std::unique_ptr<nanommo::Window>> window_;
  RenderTexture2D target_;
  nanommo::Content content_;
  std::unique_ptr<nanommo::Renderer> renderer_;
  std::unique_ptr<nanommo::PostProcess> post_;
};

TEST_F(Looks, AFrameIsTheSameOnceAnotherQualityHasBeenAndGone) {
  const Frame before = Draw(nanommo::Quality::kHigh);
  Draw(nanommo::Quality::kLow);

  EXPECT_EQ(Draw(nanommo::Quality::kHigh), before);
}

TEST_F(Looks, LowAndHighQualityDrawDifferentFramesInTheInksOfAPrint) {
  const Frame low = Draw(nanommo::Quality::kLow);
  const Frame high = Draw(nanommo::Quality::kHigh);

  EXPECT_FLOAT_EQ(renderer_->atmosphere().inked, 1.0f);
  EXPECT_GT(Colors(low), 500);
  EXPECT_GT(Colors(high), 500);
  EXPECT_NE(low, high);
}

}  // namespace
