#ifndef NANOMMO_CLIENT_FIGURES_ATTENTION_H_
#define NANOMMO_CLIENT_FIGURES_ATTENTION_H_

#include <cstdint>
#include <map>
#include <vector>

#include "client/figures/animator.h"

namespace nanommo {

/// Whom the people of a land look at. Townsfolk turn their heads after a player
/// who comes by, and a player who stands looks at the target or at who is near.
class Attention {
 public:
  /// In meters. A look that began ends further away.
  static constexpr float kNotices = 5.0f;
  static constexpr float kLoses = 6.5f;
  /// Radians to a side, past which they don't see anyone.
  static constexpr float kSees = 1.9f;
  /// Radians that a head turns to a side, at most.
  static constexpr float kTurns = 1.0f;

  /// Adds to Figure::glance.
  void Update(std::vector<Figure>& figures, float seconds);

 private:
  struct Look {
    /// Who() is looked at, or 0.
    uint64_t at = 0;
    /// Seconds since they came near.
    float near = 0.0f;
    float turned = 0.0f;
    bool seen = false;
  };

  std::map<uint64_t, Look> looks_;
};

}  // namespace nanommo

#endif  // NANOMMO_CLIENT_FIGURES_ATTENTION_H_
