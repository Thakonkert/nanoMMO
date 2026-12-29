#ifndef NANOMMO_CLIENT_SOUND_SCORE_H_
#define NANOMMO_CLIENT_SOUND_SCORE_H_

namespace nanommo {

/// Volumes of a separate song, such as that of a cinematic, and of the music
/// that gives way to it. Apart from raylib for tests.
///
/// ```
///   music   1 ____            ______ 1
///                 \__________/
///   song            __________
///           0 _____/          \_____ 0
///             wanted ------>|
/// ```
class Score {
 public:
  /// Seconds.
  static constexpr float kFades = 1.4f;

  /// `loaded` is false until the song can play. The music waits for it.
  void Update(float seconds, bool wanted, bool loaded);

  /// Whether the song isn't silent yet.
  bool sounds() const { return song_ > 0.0f; }
  float song() const { return song_; }
  float music() const { return 1.0f - song_; }

 private:
  float song_ = 0.0f;
};

}  // namespace nanommo

#endif  // NANOMMO_CLIENT_SOUND_SCORE_H_
