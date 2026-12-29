#ifndef NANOMMO_CLIENT_PLATFORM_FULL_SCREEN_H_
#define NANOMMO_CLIENT_PLATFORM_FULL_SCREEN_H_

#include <optional>

namespace nanommo {

/// False where the system has no such mode for a window or a page, as in the
/// browser of an iPhone.
bool CanFillScreen();

bool FillsScreen();

/// Asks for it. The change comes frames later on macOS and in a browser, which
/// refuses it unless a key or a button was pressed shortly before.
void FillScreen(bool fill);

/// Keeps the setting and the window the same. The system changes the window as
/// well, for example on Escape or by the green button of macOS.
class FullScreenSetting {
 public:
  /// Takes the setting, which it changes to follow the window, and the state
  /// of the window. Returns what to ask the window for. now is in seconds.
  std::optional<bool> Follow(bool& wanted, bool fills, double now);

 private:
  bool wanted_ = false;
  bool fills_ = false;
  std::optional<double> asked_at_;
};

}  // namespace nanommo

#endif  // NANOMMO_CLIENT_PLATFORM_FULL_SCREEN_H_
