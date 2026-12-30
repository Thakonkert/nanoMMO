#ifndef NANOMMO_SERVER_WORLD_DELVE_H_
#define NANOMMO_SERVER_WORLD_DELVE_H_

#include <cstdint>
#include <memory>
#include <optional>
#include <vector>

#include "absl/status/status.h"

#include "common/content/dungeon.pb.h"
#include "common/content/world.pb.h"
#include "common/protocol/nanommo.pb.h"
#include "common/terrain/paths.h"
#include "common/terrain/place.h"
#include "common/terrain/terrain.h"
#include "server/world/scene.h"

namespace nanommo {

/// Shared by the copies of a land, and by joined lands.
struct CopyGround {
  Tiles tiles;
  std::shared_ptr<Paths> paths;
};

CopyGround MakeGround(std::vector<Terrain> terrains);

/// The ground of a land by the number of cleared stages, from none to all.
/// Copies of a dungeon share it, since the paths take a while to make.
using StageGrounds = std::vector<CopyGround>;
StageGrounds GroundsOf(const world::Land& land, Terrain terrain);

/// The stages of a dungeon copy, from talking to somebody to a boss. World
/// opens the doors and calls the monsters.
///
/// ```
///   Use(), Meet(), Kill() --> done --> Advance() --> ground of the next stage
///         |
///         +--> a device out of order --> TakeWoken() --> monsters around it
/// ```
class Delve {
 public:
  explicit Delve(Scene& scene) : scene_(scene) {}

  void Start(const world::Land& land,
             std::shared_ptr<const StageGrounds> grounds);

  bool staged() const { return !land_.stages().empty(); }
  /// nullptr for a land without stages, and once all are cleared.
  const dungeon::Stage* stage() const;
  int cleared() const { return cleared_; }

  /// `device` is from 1. Fails out of reach, and for one in use already.
  absl::Status Use(uint32_t id, uint32_t device);
  /// By kind.
  void Meet(uint32_t npc);
  void Kill(uint32_t monster);

  /// Moves on once the stage is cleared, and returns the ground to change to.
  const CopyGround* Advance();

  struct Woken {
    uint32_t kind = 0;
    uint32_t count = 0;
    Place around;
  };
  std::vector<Woken> TakeWoken();

  /// Where the dead return to. nullopt without stages.
  std::optional<Place> back() const;

  /// nullopt without stages.
  std::optional<protocol::Dungeon> Shown() const;

 private:
  Scene& scene_;
  world::Land land_;
  std::shared_ptr<const StageGrounds> grounds_;
  int cleared_ = 0;
  bool done_ = false;
  uint32_t lit_ = 0;
  uint32_t killed_ = 0;
  uint32_t used_ = 0;
  uint32_t uses_ = 0;
  std::vector<Woken> woken_;
};

}  // namespace nanommo

#endif  // NANOMMO_SERVER_WORLD_DELVE_H_
