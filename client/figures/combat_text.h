#ifndef NANOMMO_CLIENT_FIGURES_COMBAT_TEXT_H_
#define NANOMMO_CLIENT_FIGURES_COMBAT_TEXT_H_

#include <cstdint>
#include <string>
#include <vector>

#include <raylib.h>

#include "client/figures/animator.h"
#include "common/protocol/nanommo.pb.h"

namespace nanommo {

/// A number that rises over a unit, such as a hit's damage.
struct Popup {
  std::string text;
  /// A monster's id, or else a player's.
  uint32_t unit = 0;
  bool monster = false;
  Color color = WHITE;
  float scale = 1.0f;
  /// From 0 for a hit like your usual ones or lighter to 1 for one that's more
  /// than twice as hard.
  float heavy = 0.0f;
  /// Counts the hits, which take turns at where they rise.
  uint32_t turn = 0;
  /// In seconds.
  float age = 0.0f;
};

/// How a number is drawn at its age. It lands large and settles. Your hits on
/// monsters stay with their cut and are gone after 1.1 s, and the others rise
/// once they have been read.
///
/// ```
///  scale 1.25 \                                rise       ___--- 1.2 m
///             \      ___                                /
///        1     \____/   \____ ... 0.85        0 ______/
///        s     0.09  0.18     1.5              0      0.3    1.5
/// ```
struct PopupPose {
  float scale = 1.0f;
  /// Meters.
  float rise = 0.0f;
  float shown = 1.0f;
};

/// Whether the number is on a cut of a brush, as your hits on monsters are.
bool OnCut(const Popup& popup);

PopupPose PoseOf(const Popup& popup);

/// Apart from the drawing, which lets it be tested without a window.
class CombatText {
 public:
  /// In seconds.
  static constexpr float kLife = 1.5f;

  void Add(const protocol::Event& event, uint32_t you);

  void Update(float seconds);

  const std::vector<Popup>& popups() const { return popups_; }

 private:
  /// Your hits take turns at a few places, and a quick fourth one would be
  /// written over the first.
  void LeavePlaceTo(const Popup& hit);

  std::vector<Popup> popups_;
  /// The average of your last hits, or 0 before the first.
  float usual_ = 0.0f;
  uint32_t yours_ = 0;
  uint32_t theirs_ = 0;
};

void DrawCombatText(const CombatText& text, const std::vector<Figure>& figures,
                    const Camera3D& camera);

}  // namespace nanommo

#endif  // NANOMMO_CLIENT_FIGURES_COMBAT_TEXT_H_
