// Feet on the ground are green. W A S D Q E command the policy.
//   nanommo_rl_view [policy.json]

#include <algorithm>
#include <array>
#include <format>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>

#include <raylib.h>

#include "common/reinforcement-learning/body.h"
#include "common/reinforcement-learning/walker.h"
#include "tools/reinforcement-learning/drawing.h"

namespace nanommo {
namespace {

constexpr Color kGround = {118, 128, 96, 255};

}  // namespace
}  // namespace nanommo

int main(int argc, char** argv) {
  using nanommo::SpiderBody;
  std::unique_ptr<nanommo::SpiderWalker> walker;
  if (argc > 1) {
    std::ifstream file(argv[1]);
    std::stringstream json;
    json << file.rdbuf();
    walker = std::make_unique<nanommo::SpiderWalker>(json.str());
    walker->Reset(0, 0, 0);
  }
  SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_WINDOW_HIGHDPI);
  InitWindow(1280, 720, "Spider");
  SetTargetFPS(60);
  {
    nanommo::Painter painter;
    SpiderBody standing;
    standing.Reset(0, 0, 0, 0);
    std::array<float, nanommo::kSpiderJoints> still{};
    Camera3D camera = {};
    camera.up = {0, 1, 0};
    camera.fovy = 40;
    camera.projection = CAMERA_PERSPECTIVE;
    double ahead = 0;
    while (!WindowShouldClose()) {
      if (IsKeyPressed(KEY_R)) {
        standing.Reset(0, 0, 0, 0);
        if (walker) walker->Reset(0, 0, 0);
      }
      const nanommo::SpiderCommand command = nanommo::FromKeys();
      // Fixed 50 Hz simulation step.
      ahead += GetFrameTime();
      for (int k = 0; ahead >= SpiderBody::kControlStep && k < 5; k++) {
        if (walker) {
          walker->Step(command);
        } else {
          standing.Step(still);
        }
        ahead -= SpiderBody::kControlStep;
      }
      ahead = std::min(ahead, SpiderBody::kControlStep);
      const SpiderBody& spider = walker ? walker->body() : standing;

      const Vector3 body = nanommo::ToScreen(spider.data().qpos);
      camera.target = {body.x, 0.08f, body.z};
      camera.position = {body.x + 0.9f, 0.55f, body.z + 0.9f};
      int down = 0;
      for (bool foot : spider.FeetDown()) down += foot;

      BeginDrawing();
      ClearBackground({150, 172, 190, 255});
      BeginMode3D(camera);
      DrawPlane({body.x, 0, body.z}, {40, 40}, nanommo::kGround);
      DrawGrid(80, 0.25f);
      nanommo::DrawSpider(painter, spider);
      EndMode3D();
      DrawText(std::format("feet down {} of 8", down).c_str(), 20, 20, 24,
               RAYWHITE);
      EndDrawing();
    }
  }
  CloseWindow();
}
