#ifndef NANOMMO_CLIENT_SCENERY_FIREWORK_SHOWS_H_
#define NANOMMO_CLIENT_SCENERY_FIREWORK_SHOWS_H_

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include <raylib.h>

#include "client/scenery/fireworks.h"
#include "common/content/fireworks.h"
#include "common/terrain/place.h"
#include "common/terrain/terrain.h"

namespace nanommo {

/// A shell of a show.
struct ShowShell {
  std::string kind;
  /// Seconds since the Unix epoch.
  double launch = 0.0;
  LocalPlace at;
  /// Meters over the ground.
  float over = 0.0f;
  float size = 1.0f;
  uint32_t seed = 0;
};

/// Whether the day of `now` in UTC is one of the show.
bool InSeason(const fireworks::Show& show, double now);

/// The shells launched from `from` up to `to`, in seconds since the Unix epoch.
/// They depend on the show and the time alone, which gives all clients the same
/// ones. The first of the finale bursts in the middle and the highest, for the
/// digits of the year.
///
/// ```
///   0         apart     2 apart          lasts              every
///   |---------|---------|----- ... ------|------------------|--> the next show
///   volley    volley    volley           finale    dark
/// ```
std::vector<ShowShell> ShellsOf(const fireworks::Show& show, double from,
                                double to);

/// Launches the shows of data/fireworks.txtpb.
class FireworkShows {
 public:
  explicit FireworkShows(const fireworks::Fireworks& content)
      : shows_(content.shows().begin(), content.shows().end()) {}

  struct Sky {
    std::string_view land;
    const Terrain& terrain;
    /// See Darkness().
    float darkness = 0.0f;
  };

  /// Launches what is due between two times over a land. A client that comes in
  /// late, or that was away for longer than a second, sees the next volley.
  void Update(double from, double to, const Sky& sky, Vector3 eye,
              Fireworks& fireworks) const;

 private:
  std::vector<fireworks::Show> shows_;
};

}  // namespace nanommo

#endif  // NANOMMO_CLIENT_SCENERY_FIREWORK_SHOWS_H_
