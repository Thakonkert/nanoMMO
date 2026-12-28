// Feet on the ground are green. W A S D Q E command the policy.
//   nanommo_rl_view <policy.json>
//   nanommo_rl_view [creature]     stands still, the spider by default

#include <algorithm>
#include <exception>
#include <format>
#include <iostream>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include <raylib.h>
#include "machine-learning/body.h"
#include "machine-learning/creature.h"
#include "machine-learning/drawing.h"
#include "machine-learning/policy.h"
#include "machine-learning/walker.h"

namespace nanommo {
namespace {

constexpr Color kGround = {118, 128, 96, 255};

}  // namespace
}  // namespace nanommo

int main(int argc, char** argv) {
  using nanommo::CreatureBody;
  const std::string shown = argc > 1 ? argv[1] : "spider";
  const nanommo::Creature* creature = nanommo::FindCreature(shown);
  std::unique_ptr<nanommo::CreatureWalker> walker;
  if (creature == nullptr) {
    try {
      nanommo::Policy policy = nanommo::LoadPolicy(shown);
      creature = policy.creature;
      walker = std::make_unique<nanommo::CreatureWalker>(std::move(policy));
      walker->Reset(0, 0, 0);
    } catch (const std::exception& error) {
      std::cerr << error.what() << "\n";
      return 2;
    }
  }
  SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_WINDOW_HIGHDPI);
  InitWindow(1280, 720, creature->name.c_str());
  SetTargetFPS(60);
  {
    nanommo::Painter painter;
    CreatureBody standing(*creature);
    standing.Reset(0, 0, 0, 0);
    const std::vector<float> still(creature->joints());
    double ahead = 0;
    while (!WindowShouldClose()) {
      if (IsKeyPressed(KEY_R)) {
        standing.Reset(0, 0, 0, 0);
        if (walker) walker->Reset(0, 0, 0);
      }
      const nanommo::WalkCommand command = nanommo::FromKeys(*creature);
      // Fixed 50 Hz simulation step.
      ahead += GetFrameTime();
      for (int k = 0; ahead >= CreatureBody::kControlStep && k < 5; k++) {
        if (walker) {
          walker->Step(command);
        } else {
          standing.Step(still);
        }
        ahead -= CreatureBody::kControlStep;
      }
      ahead = std::min(ahead, CreatureBody::kControlStep);
      const CreatureBody& body = walker ? walker->body() : standing;
      const Vector3 at = nanommo::ToScreen(body.data().qpos);
      int down = 0;
      for (bool foot : body.FeetDown()) down += foot;

      BeginDrawing();
      ClearBackground({150, 172, 190, 255});
      BeginMode3D(nanommo::CameraAt(body));
      DrawPlane({at.x, 0, at.z}, {40, 40}, nanommo::kGround);
      DrawGrid(80, 0.25f);
      nanommo::DrawCreature(painter, body);
      EndMode3D();
      DrawText(std::format("feet down {} of {}", down, creature->legs.size())
                   .c_str(),
               20, 20, 24, RAYWHITE);
      EndDrawing();
    }
  }
  CloseWindow();
}
