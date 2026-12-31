#ifndef NANOMMO_CLIENT_FIGURES_BARRIER_SHARDS_H_
#define NANOMMO_CLIENT_FIGURES_BARRIER_SHARDS_H_

#include <array>
#include <cstdint>
#include <map>
#include <vector>

#include <raylib.h>

#include "client/figures/animator.h"
#include "client/figures/pieces.h"

namespace nanommo {

/// Draws a barrier of Campus Martius (server/world/barriers.h) as a ring of
/// clear shards, whose number follows its health.
///
/// ```
///   shard      grows          stands           shatters
///              kGrows s       health > k / N   kFalls s
///   health     restored       ------------>    lost
/// ```
class BarrierShards {
 public:
  static constexpr int kShards = 20;
  /// Seconds.
  static constexpr float kGrows = 0.5f;
  static constexpr float kFalls = 1.1f;

  void Update(const std::vector<Figure>& figures, float seconds);
  void Draw(Pieces& pieces) const;

  /// Shards of a barrier with this much health, one at the least.
  static int Left(int health, int max_health);

 private:
  struct Shard {
    bool stands = false;
    /// Seconds since it grew or shattered.
    float since = 60.0f;
  };

  struct Ring {
    Vector3 middle{};
    float radius = 0.0f;
    float height = 0.0f;
    Color color = WHITE;
    std::array<Shard, kShards> shards;
    bool seen = false;
  };

  static void DrawShard(const Ring& ring, uint32_t id, int index,
                        Pieces& pieces);
  static void DrawSplinters(const Ring& ring, uint32_t id, int index,
                            Pieces& pieces);

  /// By monster id.
  std::map<uint32_t, Ring> rings_;
};

}  // namespace nanommo

#endif  // NANOMMO_CLIENT_FIGURES_BARRIER_SHARDS_H_
