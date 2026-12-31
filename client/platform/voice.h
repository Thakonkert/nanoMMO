#ifndef NANOMMO_CLIENT_PLATFORM_VOICE_H_
#define NANOMMO_CLIENT_PLATFORM_VOICE_H_

#include <memory>
#include <string>

namespace nanommo {

inline constexpr float kSlowestVoice = 0.5f;
inline constexpr float kFastestVoice = 3.0f;

/// Reads text aloud.
///
/// | System  | Through                                                     |
/// |---------|-------------------------------------------------------------|
/// | macOS   | AVSpeechSynthesizer                                         |
/// | Windows | SAPI, ISpVoice                                              |
/// | Linux   | spd-say of speech-dispatcher, if it's installed             |
/// | Browser | Live regions for a screen reader, and speechSynthesis       |
/// | Android | Nothing yet                                                 |
class Voice {
 public:
  struct Manner {
    /// False writes for a screen reader alone, which a browser can do.
    bool aloud = true;
    /// Times the usual speed.
    float speed = 1.0f;
    /// ISO 639-1.
    std::string language = "en";
    /// About where the player is now, which a screen reader reads at once.
    bool urgent = false;
  };

  Voice() = default;
  Voice(const Voice&) = delete;
  Voice& operator=(const Voice&) = delete;
  virtual ~Voice() = default;

  /// Returns before the text has been read.
  virtual void Speak(const std::string& text, const Manner& manner) = 0;
  virtual bool Speaking() = 0;
  virtual void Hush() = 0;
};

/// False where SystemVoice() is silent.
bool HasVoice();

std::unique_ptr<Voice> SystemVoice();

}  // namespace nanommo

#endif  // NANOMMO_CLIENT_PLATFORM_VOICE_H_
