#ifndef NANOMMO_CLIENT_UI_TIPS_H_
#define NANOMMO_CLIENT_UI_TIPS_H_

#include <array>
#include <cstddef>
#include <optional>
#include <span>
#include <string>

#include <imgui.h>

#include "client/platform/key_table.h"

namespace nanommo {

struct Tip {
  const char* text;
  /// Is about the keyboard or the mouse, and left out on a touch screen.
  bool keys = false;
  /// Whose keys $0 and $1 stand for in the text.
  std::array<Action, 2> names{};
};

std::span<const Tip> LoadingTips();
std::span<const Tip> DeathTips();

/// Starts at a random tip and advances each time a screen opens.
class Tips {
 public:
  explicit Tips(std::span<const Tip> tips) : tips_(tips) {}

  void Follow(bool up, bool touch);

  const char* text() const { return at_ ? tips_[*at_].text : nullptr; }
  /// Translated and with the player's keys. Empty before the first one.
  std::string Words() const;

 private:
  std::span<const Tip> tips_;
  std::optional<std::size_t> at_;
  bool up_ = false;
};

void DrawTip(ImDrawList* draw, ImFont* title, ImFont* text,
             const std::string& tip, float y, bool above, float alpha);

}  // namespace nanommo

#endif  // NANOMMO_CLIENT_UI_TIPS_H_
