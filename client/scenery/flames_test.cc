#include "client/scenery/flames.h"

#include <vector>

#include <raylib.h>
#include "gtest/gtest.h"

#include "client/platform/window.h"
#include "client/scenery/atmosphere.h"
#include "client/scenery/campfires.h"
#include "common/protocol/nanommo.pb.h"

TEST(Flames, BurnUntilTheyAreOutAndStartAgainWithEachFrame) {
  const auto window = nanommo::Window::Create(
      "flames", 64, 64, nanommo::Window::Visibility::kHidden);
  ASSERT_TRUE(window.ok()) << window.status();
  nanommo::Fires fires;
  const Camera3D camera{.position = {0.0f, 2.0f, 5.0f},
                        .up = {0.0f, 1.0f, 0.0f}};
  fires.Start(camera, 1.0f);
  EXPECT_NEAR(fires.right().x, 1.0f, 1e-3f);
  EXPECT_GT(fires.toward().z, 0.9f);
  fires.Add({.wide = 0.3f});
  const int one = fires.triangles();
  EXPECT_GT(one, 0);
  fires.Add({.left = 0.0f});
  EXPECT_EQ(fires.triangles(), one);
  fires.Add({.at = {3.0f, 0.0f, 0.0f}});
  EXPECT_EQ(fires.triangles(), 2 * one);
  fires.Start(camera, 1.0f);
  EXPECT_EQ(fires.triangles(), 0);
  fires.AddHalo({.along = {0.0f, 0.0f, 1.0f}, .reach = 0.5f});
  EXPECT_GT(fires.triangles(), 0);
}

TEST(Flames, LightTheLandFartherWhenTheyAreTaller) {
  const std::vector<nanommo::PointLight> lights =
      nanommo::FlameLights({{.tall = 0.3f}, {.tall = 1.2f}});
  ASSERT_EQ(lights.size(), 2u);
  EXPECT_LT(lights[0].reach, lights[1].reach);
  EXPECT_LT(lights[0].color[0], lights[1].color[0]);
}

TEST(Flames, ShowThroughTheSmokeOfTheirCampfire) {
  constexpr int kSide = 64;
  const auto window = nanommo::Window::Create(
      "flames", kSide, kSide, nanommo::Window::Visibility::kHidden);
  ASSERT_TRUE(window.ok()) << window.status();
  const Camera3D camera{.position = {0.0f, 1.5f, 6.0f},
                        .target = {0.0f, 1.5f, 0.0f},
                        .up = {0.0f, 1.0f, 0.0f},
                        .fovy = 40.0f,
                        .projection = CAMERA_PERSPECTIVE};
  const RenderTexture2D target = LoadRenderTexture(kSide, kSide);
  BeginTextureMode(target);
  ClearBackground(BLACK);
  BeginMode3D(camera);
  nanommo::DrawCampfireSmoke({{0.0f, 0.0f, 0.0f}}, camera, {}, {}, 1.0f, 3.0f);
  DrawCube({0.0f, 1.5f, -1.0f}, 9.0f, 9.0f, 0.1f, RED);
  EndMode3D();
  EndTextureMode();
  const Image image = LoadImageFromTexture(target.texture);
  int hidden = 0;
  for (int y = 0; y < kSide; ++y) {
    for (int x = 0; x < kSide; ++x) {
      hidden += GetImageColor(image, x, y).r == RED.r ? 0 : 1;
    }
  }
  EXPECT_EQ(hidden, 0);
  UnloadImage(image);
  UnloadRenderTexture(target);
}
