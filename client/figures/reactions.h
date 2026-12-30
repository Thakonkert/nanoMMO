#ifndef NANOMMO_CLIENT_FIGURES_REACTIONS_H_
#define NANOMMO_CLIENT_FIGURES_REACTIONS_H_

#include <cstdint>
#include <map>
#include <vector>

#include <raylib.h>

#include "client/figures/animator.h"

namespace nanommo {

/// How monsters and players take blows.
///
/// ```
///   monster   flash, rock back, tumble in the air
///   player    pale, then red  1 \_________
///             flinch          _/--\______    kFlinchIn, Held, Out
///             rock back and shove
/// ```
///
/// The server leaves a shoved player in place. Blows between players start as
/// the client sees them land, and those of monsters with the server's event.
class Reactions {
 public:
  /// In seconds.
  static constexpr float kFlashTime = 0.15f;
  /// In radians at most, and in seconds to get there and back.
  static constexpr float kRock = 0.3f;
  static constexpr float kRockIn = 0.03f;
  static constexpr float kRockOut = 0.12f;
  /// In radians for each meter up.
  static constexpr float kTumble = 0.6f;
  /// In meters for a weight of 1, and in seconds to get back.
  static constexpr float kShove = 0.2f;
  static constexpr float kShoveOut = 0.16f;
  /// Of a player, in seconds.
  static constexpr float kStruckTime = 0.36f;
  static constexpr float kFlurry = 0.4f;
  static constexpr float kFlinchIn = 0.05f;
  static constexpr float kFlinchHeld = 0.12f;
  static constexpr float kFlinchOut = 0.45f;
  static constexpr float kPlayerRockOut = 0.2f;
  /// In seconds, in which the event of a blow that has been seen comes in.
  static constexpr float kKnown = 0.5f;
  /// In meters, how far a monster that struck a player is at most.
  static constexpr float kStrikesFrom = 9.0f;
  /// In seconds, long enough for a monster thrown up to come down.
  static constexpr float kHeld = 2.0f;

  void Hit(uint32_t monster, uint32_t player);

  /// `weight` is that of the Beat.
  void HitRival(uint32_t rival, uint32_t player, float weight);

  /// Damage to a player by the server, whose event doesn't say from whom. It
  /// is taken for that of a monster that strikes beside them. Without one, as
  /// in a fire, the player turns red and stands still.
  void Hurt(uint32_t player, uint32_t amount);

  void Update(float seconds);

  void Apply(std::vector<Figure>& figures);

 private:
  struct Blow {
    /// Who() of the attacker, or 0.
    uint64_t by = 0;
    float age = 0.0f;
    float away = 0.0f;
    bool aimed = false;
    float weight = 0.0f;
    /// The first of a flurry turns the player pale, and the rest red.
    bool first = true;
    /// Health lost, for a blow that Apply() has yet to find the attacker of.
    uint32_t amount = 0;
    /// In meters east and south, now and when the blow landed.
    Vector2 shoved{0.0f, 0.0f};
    Vector2 from{0.0f, 0.0f};
  };

  /// Starts a blow on a player over the last one.
  Blow& Strike(uint32_t player);
  static void FindAttacker(const Figure& struck,
                           const std::vector<Figure>& figures, Blow& blow);
  void ApplyTo(Figure& figure, Blow& blow) const;

  /// By Who().
  std::map<uint64_t, Blow> blows_;
};

}  // namespace nanommo

#endif  // NANOMMO_CLIENT_FIGURES_REACTIONS_H_
