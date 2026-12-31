#ifndef NANOMMO_SERVER_WORLD_BARRIERS_H_
#define NANOMMO_SERVER_WORLD_BARRIERS_H_

#include <chrono>
#include <cstdint>

#include "common/content/campus.pb.h"
#include "common/content/monsters.h"
#include "common/protocol/nanommo.pb.h"
#include "server/world/walking.h"

namespace nanommo {

class Field;
class Scene;

/// The barriers around the bosses of the standards in Campus Martius. While one
/// stands, its boss takes no damage and doesn't act, and a blow aimed at the
/// boss lands on the barrier.
///
/// ```
///                 health at 0
///   standing  ------------------->  broken
///   collider  <-------------------  open
///      ^       boss at full health
///      |       for Field::kMends
///      |
///   Raise(), with each new boss
/// ```
class Barriers {
 public:
  Barriers(Scene& scene, Field& field) : scene_(scene), field_(field) {}

  /// Replaces the barrier of a standard. Its faction can't hurt it.
  void Raise(const campus::Point& point, uint32_t faction);

  /// Opens those at 0 health and announces it in the land.
  void Break();

  /// Closes those whose boss has had full health for Field::kMends.
  void Restore(std::chrono::nanoseconds time);

 private:
  /// Makes the standing ones the scene's colliders, and moves the players in
  /// them to their edge.
  void Enclose();

  Scene& scene_;
  Field& field_;
};

/// Colliders of the barriers in a snapshot, equal to the server's, for
/// client-side prediction.
Built BarriersIn(const protocol::World& seen, const MonsterTable& monsters);

}  // namespace nanommo

#endif  // NANOMMO_SERVER_WORLD_BARRIERS_H_
