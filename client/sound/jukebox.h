#ifndef NANOMMO_CLIENT_SOUND_JUKEBOX_H_
#define NANOMMO_CLIENT_SOUND_JUKEBOX_H_

#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <random>
#include <span>
#include <string>
#include <vector>

#include "common/content/world.pb.h"

namespace nanommo {

/// When the music plays and how loud, apart from raylib for tests.
class Jukebox {
 public:
  /// In seconds.
  static constexpr float kFadeIn = 3.0f;
  static constexpr float kFadeOut = 1.5f;
  static constexpr float kCrossfade = 5.0f;
  static constexpr float kRest = 6.0f;
  /// How long the player has to be in a place before its music starts, which
  /// keeps a walk along a border from changing it back and forth.
  static constexpr float kSettle = 4.0f;

  /// kChange starts a song while the one before fades out.
  enum class Cue { kNothing, kStart, kChange, kStop };

  struct Now {
    bool in_world = false;
    /// The next song is being fetched.
    bool coming = false;
    bool playing = false;
    /// The song that plays is one of the place.
    bool fits = true;
  };

  Cue Update(float seconds, const Now& now);

  /// From 0 to 1.
  float volume() const { return volume_; }
  /// Of the song before, after a kChange.
  float leaving() const { return leaving_; }

 private:
  float volume_ = 0.0f;
  float leaving_ = 0.0f;
  float rest_ = 0.0f;
  float elsewhere_ = 0.0f;
  bool started_ = false;
};

/// Shuffled, with each song once a round.
class Playlist {
 public:
  Playlist(size_t songs, uint32_t seed) : songs_(songs), random_(seed) {}

  /// From 0. There has to be a song.
  size_t Next();

 private:
  size_t songs_;
  std::mt19937 random_;
  std::vector<size_t> round_;
  bool played_ = false;
  size_t last_ = 0;
};

/// The songs of each land and of guild wars. A song is an index into the files.
class Programs {
 public:
  /// A place whose songs aren't among the files has all of them.
  Programs(std::span<const std::string> files, const world::World& world,
           uint32_t seed);

  /// War songs play in the open lands.
  std::optional<size_t> Next(int land, bool war);
  bool Has(int land, bool war, size_t song) const;

 private:
  struct Program {
    std::vector<size_t> songs;
    Playlist playlist;
  };

  static constexpr int kWar = -1;
  int PlaceOf(int land, bool war) const;

  std::map<int, Program> programs_;
  std::vector<bool> open_;
};

}  // namespace nanommo

#endif  // NANOMMO_CLIENT_SOUND_JUKEBOX_H_
