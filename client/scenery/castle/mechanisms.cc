#include "client/scenery/castle/mechanisms.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <vector>

#include <raylib.h>
#include <raymath.h>

#include "client/render/triangles.h"
#include "client/scenery/castle/devices.h"
#include "client/scenery/castle/rooms.h"
#include "common/content/castle.h"

namespace nanommo {

namespace {

// Seconds.
constexpr float kCatch = 0.9f;

Mesh Raised(Works& works, const std::vector<Lamp>& lamps,
            const CastlePlan& plan) {
  Bake(works, lamps, {}, plan, {}, 6.0f);
  Mesh mesh = works.main.Upload();
  FreeCopies(&mesh);
  return mesh;
}

BoundingBox Around(Vector3 at, float reach, float tall) {
  return {{at.x - reach, at.y - 0.2f, at.z - reach},
          {at.x + reach, at.y + tall, at.z + reach}};
}

}  // namespace

Mechanisms::Mechanisms(const world::Land& land,
                       const std::vector<Lamp>& lamps) {
  const Quarry quarry(land.castle().look());
  const CastlePlan plan = PlanOf(land.castle());
  for (const Doorway& door : plan.walk.doorways) {
    if (door.after == 0) {
      continue;
    }
    Works works;
    AddGrille(works, quarry, door);
    Gate& gate = gates_.emplace_back();
    gate.after = door.after;
    gate.at = {door.x, door.sill, door.z};
    gate.lift = GrilleLift(door);
    gate.mesh = Raised(works, lamps, plan);
    gate.box = Around(gate.at, door.half + 0.4f, 2.0f * (door.top - door.sill));
  }
  for (int stage = 0; stage < land.stages_size(); ++stage) {
    const dungeon::Stage& own = land.stages(stage);
    for (int k = 0; k < own.devices_size(); ++k) {
      const dungeon::Device& device = own.devices(k);
      const Vector3 foot{device.x(), plan.ground, device.z()};
      Placed& placed = devices_.emplace_back();
      placed.kind = device.kind();
      placed.stage = stage;
      placed.number = k;
      placed.at = foot;
      placed.size = device.size();
      Works still;
      Works live;
      if (device.kind() == dungeon::Device::BRAZIER) {
        AddBrazier(still, quarry, foot);
        AddBrazierFire(live, quarry, {});
      } else {
        AddBellFrame(still, quarry, foot, device.size());
        AddBell(live, quarry, device.size());
        live.main.Move({foot.x, foot.y + BellHangs(device.size()), foot.z});
        Bake(live, lamps, {}, plan, {}, 6.0f);
        live.main.Move({-foot.x, -foot.y - BellHangs(device.size()), -foot.z});
      }
      placed.still = Raised(still, lamps, plan);
      placed.live = live.main.Upload();
      FreeCopies(&placed.live);
      placed.box = Around(placed.at, 1.6f, 3.2f);
    }
  }
}

Mechanisms::~Mechanisms() {
  for (Gate& gate : gates_) {
    UnloadMesh(gate.mesh);
  }
  for (Placed& device : devices_) {
    UnloadMesh(device.still);
    UnloadMesh(device.live);
  }
}

void Mechanisms::Update(float seconds, const protocol::Dungeon& shown,
                        bool at_once) {
  heard_.clear();
  const int cleared = static_cast<int>(shown.cleared());
  // A new copy of the dungeon.
  at_once = at_once || cleared < cleared_;
  // The use that clears a stage arrives with the next one.
  const int used_in = std::min(cleared_, cleared);
  for (Gate& gate : gates_) {
    const bool open = gate.after <= cleared;
    if (open && gate.raised == 0.0f && !at_once) {
      heard_.push_back({.kind = Heard::Kind::kGate, .at = gate.at});
    }
    const float step = at_once ? 1.0f : seconds / kRaise;
    gate.raised = std::clamp(gate.raised + (open ? step : -step), 0.0f, 1.0f);
  }
  for (Placed& device : devices_) {
    if (device.kind == dungeon::Device::BRAZIER) {
      const bool lit =
          device.stage < cleared ||
          (device.stage == cleared && (shown.lit() >> device.number & 1) != 0);
      if (lit && device.burning == 0.0f && !at_once) {
        heard_.push_back({.kind = Heard::Kind::kFire, .at = device.at});
      }
      const float step = at_once ? 1.0f : seconds / kCatch;
      device.burning =
          std::clamp(device.burning + (lit ? step : -step), 0.0f, 1.0f);
      continue;
    }
    device.rung += seconds;
    if (!at_once && shown.uses() != uses_ && device.stage == used_in &&
        device.number + 1 == static_cast<int>(shown.used())) {
      device.rung = 0.0f;
      heard_.push_back(
          {.kind = Heard::Kind::kBell, .at = device.at, .size = device.size});
    }
  }
  cleared_ = cleared;
  uses_ = shown.uses();
}

void Mechanisms::Draw(const Material& material,
                      const std::function<bool(const BoundingBox&)>& shown,
                      const std::function<void(const Mesh&, const Material&,
                                               const Matrix&)>& draw) const {
  for (const Gate& gate : gates_) {
    if (shown(gate.box)) {
      // Slow to start, and to stop.
      const float share =
          gate.raised * gate.raised * (3.0f - 2.0f * gate.raised);
      draw(gate.mesh, material, MatrixTranslate(0.0f, share * gate.lift, 0.0f));
    }
  }
  for (const Placed& device : devices_) {
    if (!shown(device.box)) {
      continue;
    }
    draw(device.still, material, MatrixIdentity());
    if (device.kind == dungeon::Device::BRAZIER) {
      if (device.burning > 0.0f) {
        const float size = std::sqrt(device.burning);
        draw(device.live, material,
             MatrixMultiply(
                 MatrixScale(0.6f + 0.4f * size, size, 0.6f + 0.4f * size),
                 MatrixTranslate(device.at.x,
                                 device.at.y + 1.04f * (1.0f - size),
                                 device.at.z)));
      }
      continue;
    }
    // A larger bell swings slower.
    const float pace = 5.2f / std::sqrt(std::max(device.size, 0.2f));
    const float swing =
        0.6f * std::exp(-0.55f * device.rung) * std::sin(pace * device.rung);
    draw(device.live, material,
         MatrixMultiply(
             MatrixRotateX(swing),
             MatrixTranslate(device.at.x, device.at.y + BellHangs(device.size),
                             device.at.z)));
  }
}

void Mechanisms::Lights(Vector3 at, float clock,
                        std::vector<PointLight>& lights) const {
  for (const Placed& device : devices_) {
    if (device.burning == 0.0f) {
      continue;
    }
    const Lamp lamp = BrazierLamp(device.at);
    if (Vector3Distance(lamp.at, at) > lamp.reach + 14.0f) {
      continue;
    }
    const float shine = device.burning * lamp.power *
                        (1.0f + 0.06f * std::sin(9.0f * clock + device.at.x) *
                                    std::sin(5.3f * clock + device.at.z));
    lights.push_back({.at = lamp.at,
                      .color = {1.5f * shine, 0.86f * shine, 0.4f * shine},
                      .reach = lamp.reach});
  }
}

}  // namespace nanommo
