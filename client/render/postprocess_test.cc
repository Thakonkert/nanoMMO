#include "client/render/postprocess.h"

#include <algorithm>
#include <memory>
#include <utility>

#include <raylib.h>
#include "absl/status/statusor.h"
#include "gtest/gtest.h"

#include "client/platform/window.h"

namespace {

constexpr int kSide = 64;

class PostProcessTest : public testing::Test {
 protected:
  void SetUp() override {
    absl::StatusOr<std::unique_ptr<nanommo::Window>> window =
        nanommo::Window::Create("test", kSide, kSide,
                                nanommo::Window::Visibility::kHidden);
    ASSERT_TRUE(window.ok());
    window_ = *std::move(window);
    post_ = std::make_unique<nanommo::PostProcess>();
    shown_ = LoadRenderTexture(kSide, kSide);
    broken_ = LoadShaderFromMemory(nullptr, R"(#version 330
      uniform float zero;
      out vec4 color;
      void main() { color = vec4(vec3(zero / zero), 1.0); })");
  }

  void TearDown() override {
    if (window_ != nullptr) {
      UnloadShader(broken_);
      UnloadRenderTexture(shown_);
      post_.reset();
    }
  }

  Color Drawn(bool broken) {
    BeginDrawing();
    post_->Begin(nanommo::Drawing{}, kSide, kSide);
    ClearBackground(kGrey);
    if (broken) {
      BeginShaderMode(broken_);
      DrawRectangle(8, 8, 4, 4, WHITE);
      EndShaderMode();
    }
    post_->End();
    post_->DrawOnto(shown_);
    EndDrawing();
    const Image image = LoadImageFromTexture(shown_.texture);
    const Color color = GetImageColor(image, kSide / 2, kSide / 2);
    UnloadImage(image);
    return color;
  }

  // How dark the darkest pixel is round a box 30 m away.
  int DarkestOf(float fog_near, float fog_far) {
    const Camera3D camera = {.position = {0.0f, 0.0f, 0.0f},
                             .target = {0.0f, 0.0f, 30.0f},
                             .up = {0.0f, 1.0f, 0.0f},
                             .fovy = 50.0f,
                             .projection = CAMERA_PERSPECTIVE};
    BeginDrawing();
    post_->Begin(nanommo::Drawing{}, kSide, kSide);
    post_->set_sun(camera, {.fog_near = fog_near, .fog_far = fog_far});
    ClearBackground(kGrey);
    BeginMode3D(camera);
    DrawCube({0.0f, 0.0f, 30.0f}, 10.0f, 10.0f, 1.0f, kGrey);
    EndMode3D();
    post_->End();
    post_->DrawOnto(shown_);
    EndDrawing();
    const Image image = LoadImageFromTexture(shown_.texture);
    int darkest = 255;
    for (int y = kSide / 8; y < kSide * 7 / 8; ++y) {
      for (int x = kSide / 8; x < kSide * 7 / 8; ++x) {
        darkest = std::min<int>(darkest, GetImageColor(image, x, y).g);
      }
    }
    UnloadImage(image);
    return darkest;
  }

  static constexpr Color kGrey = {120, 120, 120, 255};

  std::unique_ptr<nanommo::Window> window_;
  std::unique_ptr<nanommo::PostProcess> post_;
  RenderTexture2D shown_{};
  Shader broken_{};
};

TEST_F(PostProcessTest, ABrokenPixelStaysWhereItIsAndGoesWithItsFrame) {
  const Color before = Drawn(false);
  ASSERT_GT(before.g, 60);
  EXPECT_EQ(Drawn(true).g, before.g);
  EXPECT_EQ(Drawn(false).g, before.g);
}

TEST_F(PostProcessTest, DrawsNoLinesRoundWhatTheFogTakes) {
  const int clear = DarkestOf(200.0f, 400.0f);
  const int foggy = DarkestOf(2.0f, 20.0f);
  EXPECT_LT(clear + 15, foggy);
}

}  // namespace
