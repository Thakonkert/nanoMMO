#include "client/scenery/blaze.h"

#include <raylib.h>
#include "gtest/gtest.h"

#include "client/figures/animator.h"
#include "client/platform/window.h"
#include "client/scenery/flames.h"

TEST(Blaze, BurnsOnThoseOnFireAndGrowsInLava) {
  const auto window = nanommo::Window::Create(
      "blaze", 64, 64, nanommo::Window::Visibility::kHidden);
  ASSERT_TRUE(window.ok()) << window.status();
  nanommo::Fires fires;
  const Camera3D camera{.position = {0.0f, 2.0f, 5.0f},
                        .up = {0.0f, 1.0f, 0.0f}};
  nanommo::Figure figure{.id = 3, .height = 1.8f};
  const auto shown = [&] {
    fires.Start(camera, 0.1f);
    nanommo::AddBlaze(figure, [](float, float) { return 0.0f; }, fires);
    return fires.triangles();
  };
  EXPECT_EQ(shown(), 0);
  figure.burning = true;
  EXPECT_GT(shown(), 0);
  figure.lava = true;
  EXPECT_EQ(shown(), 0);
  figure.charred = 0.5f;
  EXPECT_GT(shown(), 0);
  figure.dissolve = 1.0f;
  EXPECT_EQ(shown(), 0);
}
