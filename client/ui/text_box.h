#ifndef NANOMMO_CLIENT_UI_TEXT_BOX_H_
#define NANOMMO_CLIENT_UI_TEXT_BOX_H_

#include <span>

#include <imgui.h>

namespace nanommo {

struct TextBoxLook {
  /// Of the block, by default a shade off the window.
  ImU32 ground = 0;
  /// Of the ridge under the block.
  ImU32 edge = 0;
  /// Points at scale 1, over and under the text.
  float padding = 12.0f;
};

/// The height of a TextBox in the current font.
float TextBoxHeight(TextBoxLook look = {});

/// TextField() on a block cut by hand like the buttons, over a ridge that turns
/// ochre while it's typed in. The ridge goes up to 4.5 points below the item.
/// The next item width applies. Returns true on Enter with EnterReturnsTrue.
bool TextBox(const char* id, const char* hint, std::span<char> text,
             ImGuiInputTextFlags flags = 0, TextBoxLook look = {},
             ImGuiInputTextCallback callback = nullptr,
             void* user_data = nullptr);

}  // namespace nanommo

#endif  // NANOMMO_CLIENT_UI_TEXT_BOX_H_
