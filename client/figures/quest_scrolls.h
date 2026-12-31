#ifndef NANOMMO_CLIENT_FIGURES_QUEST_SCROLLS_H_
#define NANOMMO_CLIENT_FIGURES_QUEST_SCROLLS_H_

#include <functional>
#include <vector>

#include <raylib.h>

#include "client/figures/animator.h"
#include "client/figures/glint.h"
#include "client/render/mesh_pass.h"
#include "client/render/triangles.h"
#include "client/scenery/flames.h"

namespace nanommo {

/// The mark over an NPC with a quest, in the world. It keeps the direction that
/// the NPC stands in, as Figure::bearing has it.
struct QuestScroll {
  /// The middle of its foot.
  Vector3 at{};
  float yaw = 0.0f;
  /// For a quest to turn in. One to take is rolled up.
  bool open = false;
  /// Progress of the glint over it, [0, 1], or below 0 without one.
  float glint = -1.0f;
};

/// One for each NPC marked with '!' or '?'. `seconds` moves them up and down.
std::vector<QuestScroll> ScrollsOver(const std::vector<Figure>& figures,
                                     float seconds);

/// Meters from the camera that they are drawn to, with their fire.
inline constexpr float kScrollsFar = 80.0f;

/// The fire around one that is rolled up.
FlameRing FireAround(const QuestScroll& scroll);

/// Meters from the foot of a scroll to its top, open or rolled up.
inline constexpr float kScrollTall = 0.72f;

/// Rolled up from both ends, with a red tie that draws the two rolls together
/// and gilt cuffs. It lies level along x, and faces z.
///
/// ```
///     ____                  ____
///    |    |---.___  ___.---|    |
///    | <> |______ [] ______| <> |     from its end      .-.
///    |    |       []       |    |                      ( @ )
///    |____|---'''    '''---|____|                      ( @ )
///                                                       '-'
/// ```
std::vector<Face> ClosedScroll();

/// Unrolled between two rods, with a '?' on both sides. From its end, one sheet
/// goes through both rolls.
///
/// ```
///     .-.
///    | @ |      front is to the right, and the sheet hangs behind the rolls
///    |'-'
///    |
///     \
///    |.-.
///    | @ |
///     '-'
/// ```
std::vector<Face> OpenScroll();

/// Draws them with one mesh for each of the two.
class QuestScrolls {
 public:
  using Filter = std::function<bool(Vector3)>;

  /// Meters around the middle of a scroll.
  static constexpr float kReach = 0.6f;

  /// The shader is world.vert with world.frag.
  explicit QuestScrolls(Shader shader);
  ~QuestScrolls();

  QuestScrolls(const QuestScrolls&) = delete;
  QuestScrolls& operator=(const QuestScrolls&) = delete;

  MeshPass::Work Draw(const std::vector<QuestScroll>& scrolls,
                      const Filter& shown) const;

  MeshPass::Work DrawGlints(const std::vector<QuestScroll>& scrolls,
                            const Camera3D& camera, const Filter& shown) const;

 private:
  MeshPass::Program program_;
  Mesh closed_;
  Mesh open_;
  Glint glint_;
};

}  // namespace nanommo

#endif  // NANOMMO_CLIENT_FIGURES_QUEST_SCROLLS_H_
