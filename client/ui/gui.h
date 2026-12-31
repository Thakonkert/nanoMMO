#ifndef NANOMMO_CLIENT_UI_GUI_H_
#define NANOMMO_CLIENT_UI_GUI_H_

#include <array>
#include <optional>

#include "client/platform/gamepad.h"
#include "client/platform/page_keys.h"
#include "client/platform/touch.h"
#include "client/ui/gui_renderer.h"

namespace nanommo {

class Gui {
 public:
  Gui();
  ~Gui();

  Gui(const Gui&) = delete;
  Gui& operator=(const Gui&) = delete;

  void Begin(const Fingers& fingers, float player_scale = 1.0f);

  /// shown is false in photo mode. Input is still handled.
  void End(bool shown = true);

 private:
  /// Must run before rlImGuiBegin(), which reads the first finger as the mouse.
  void Touch(const Fingers& fingers);
  /// Hands the keys of PlayersPad() to ImGui.
  void PressPadKeys();

  std::optional<GuiRenderer> renderer_;
  std::optional<PageKeys> keys_;
  /// In the order of Gamepad::kKeys.
  std::array<bool, Gamepad::kKeys.size()> pad_keys_{};
  float applied_ = 0.0f;
  bool lifted_ = false;
};

}  // namespace nanommo

#endif  // NANOMMO_CLIENT_UI_GUI_H_
