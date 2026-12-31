#include "client/render/graphics.h"

#include <algorithm>
#include <optional>
#include <string>

#include "gtest/gtest.h"

#include "client/platform/machine.h"

namespace nanommo {
namespace {

using By = GraphicsSettings::By;

Machine Page(const std::string& gpu) {
  return {.gpu = gpu, .cores = 8, .memory = 8.0f, .page = true};
}

TEST(Graphics, AreLowOnSmallBoardsAndInSoftware) {
  const GraphicsSettings board = GraphicsFor(
      {.gpu = "ANGLE (Broadcom, V3D 7.1.7.0, OpenGL ES 3.1 Mesa 25.0.7)",
       .cores = 4,
       .memory = 8.0f,
       .page = true});
  EXPECT_EQ(board.quality, Quality::kLow);
  EXPECT_LT(board.resolution, 1.0f);
  EXPECT_EQ(board.frame_rate, 30);
  EXPECT_EQ(board.by, By::kClient);
  const GraphicsSettings software = GraphicsFor(
      Page("ANGLE (Google, Vulkan 1.3.0 (SwiftShader Device (Subzero)))"));
  EXPECT_EQ(software.quality, Quality::kLow);
  EXPECT_LT(software.resolution, board.resolution);
}

TEST(Graphics, FollowTheMachine) {
  const Machine desktop{.gpu = "Apple M3 Max", .cores = 12};
  EXPECT_EQ(GraphicsFor(desktop).quality, Quality::kHigh);
  EXPECT_EQ(GraphicsFor(
                {.gpu = "Mesa Intel(R) UHD Graphics 620 (KBL GT2)", .cores = 8})
                .quality,
            Quality::kMedium);
  EXPECT_EQ(GraphicsFor(Page("ANGLE (Apple, ANGLE Metal Renderer: Apple M3)"))
                .quality,
            Quality::kMedium);
  EXPECT_EQ(GraphicsFor({.gpu = "Adreno (TM) 740", .cores = 8, .touch = true})
                .quality,
            Quality::kMedium);
  EXPECT_EQ(GraphicsFor({.gpu = "Adreno (TM) 506", .cores = 8, .touch = true})
                .quality,
            Quality::kLow);
  Machine little = Page("");
  little.memory = 4.0f;
  EXPECT_EQ(GraphicsFor(little).quality, Quality::kLow);
}

TEST(Graphics, SpareAPageThePixelsOfADenseScreenUnlessItsGpuIsFast) {
  Machine page = Page("Intel(R) Iris(TM) Plus Graphics");
  EXPECT_EQ(GraphicsFor(page).resolution, 1.0f);
  page.density = 2.0f;
  EXPECT_EQ(GraphicsFor(page).resolution, 0.7f);
  page.memory = 4.0f;
  EXPECT_EQ(GraphicsFor(page).resolution, 0.5f);
  page = Page("ANGLE (Apple, ANGLE Metal Renderer: Apple M3)");
  page.density = 2.0f;
  EXPECT_EQ(GraphicsFor(page).resolution, 1.0f);
  EXPECT_EQ(GraphicsFor(page).density, 2.0f);
}

TEST(Graphics, KeepThePixelsPerPointThatAPlayerChose) {
  Machine page = Page("Intel(R) Iris(TM) Plus Graphics");
  const GraphicsSettings chosen{
      .quality = Quality::kHigh, .resolution = 1.0f, .by = By::kPlayer};
  EXPECT_EQ(AtDensityOf(page, chosen), chosen);
  page.density = 2.0f;
  const GraphicsSettings dense = AtDensityOf(page, chosen);
  EXPECT_EQ(dense.quality, Quality::kHigh);
  EXPECT_EQ(dense.resolution, 0.5f);
  page.density = 1.0f;
  EXPECT_EQ(AtDensityOf(page, dense), chosen);
}

TEST(Graphics, ArePickedAgainAtAnotherDensity) {
  Machine page = Page("Intel(R) Iris(TM) Plus Graphics");
  GraphicsSettings picked = GraphicsFor(page);
  picked.heavy_blows = 0.25f;
  page.density = 2.0f;
  const GraphicsSettings again = AtDensityOf(page, picked);
  EXPECT_EQ(again.by, By::kClient);
  EXPECT_EQ(again.resolution, 0.7f);
  EXPECT_EQ(again.heavy_blows, 0.25f);
  EXPECT_EQ(AtDensityOf(page, GraphicsSettings()), GraphicsSettings());
}

TEST(Graphics, MoveTheScreenByTheirShareOrNotAtAll) {
  const GraphicsSettings half{.heavy_blows = 0.5f};
  EXPECT_EQ(
      MotionOf(half, false),
      (nanommo::ScreenMotion{.blows = 0.5f, .zoom = 1.0f, .lightning = 1.0f}));
  EXPECT_EQ(
      MotionOf(half, true),
      (nanommo::ScreenMotion{.blows = 0.0f, .zoom = 0.0f, .lightning = 0.0f}));
}

TEST(Graphics, AreAmongTheChoicesHoweverLowTheyGo) {
  std::optional<GraphicsSettings> graphics = GraphicsSettings();
  int steps = 0;
  while (graphics) {
    EXPECT_NE(std::ranges::find(kResolutions, graphics->resolution),
              kResolutions.end());
    EXPECT_NE(std::ranges::find(kFrameRates, graphics->frame_rate),
              kFrameRates.end());
    const std::optional<GraphicsSettings> lower = Lower(*graphics);
    if (!lower) {
      EXPECT_EQ(graphics->quality, Quality::kLow);
      EXPECT_EQ(graphics->resolution, kResolutions.front());
      EXPECT_EQ(graphics->frame_rate, kFrameRates.front());
    }
    graphics = lower;
    ASSERT_LT(++steps, 10);
  }
  EXPECT_EQ(steps, 6);
}

TEST(Graphics, DrawLessTheLowerTheQuality) {
  const Drawing low = DrawingOf({.quality = Quality::kLow, .resolution = 0.5f});
  const Drawing medium = DrawingOf({.quality = Quality::kMedium});
  EXPECT_FALSE(low.shadows);
  EXPECT_TRUE(medium.shadows);
  EXPECT_LT(low.sight, medium.sight);
  EXPECT_EQ(low.resolution, 0.5f);
  EXPECT_EQ(DrawingOf({}), Drawing());
}

int SlowStretches(SlowFrames& frames, float seconds, int count, int rate) {
  int slow = 0;
  for (int i = 0; i < count; ++i) {
    slow += frames.Take(seconds, rate) ? 1 : 0;
  }
  return slow;
}

TEST(SlowFrames, CountOverAStretch) {
  SlowFrames frames;
  EXPECT_EQ(SlowStretches(frames, 1.0f / 60.0f, 1200, 60), 0);
  EXPECT_EQ(SlowStretches(frames, 1.0f / 50.0f, 1200, 60), 0);
  EXPECT_GT(SlowStretches(frames, 1.0f / 30.0f, 600, 60), 0);
  frames.Restart();
  EXPECT_EQ(SlowStretches(frames, 1.0f / 30.0f, 600, 30), 0);
  EXPECT_GT(SlowStretches(frames, 1.0f / 15.0f, 600, 30), 0);
}

TEST(SlowFrames, StartAgainAfterAPause) {
  SlowFrames frames;
  for (int i = 0; i < 20; ++i) {
    EXPECT_EQ(SlowStretches(frames, 1.0f / 20.0f, 60, 60), 0);
    EXPECT_FALSE(frames.Take(3.0f, 60));
  }
}

}  // namespace
}  // namespace nanommo
