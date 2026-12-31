#include "client/ui/page_parts.h"

#include <span>

#include <imgui.h>

#include "client/ui/text_box.h"
#include "client/ui/theme.h"

namespace nanommo {

float PageHead(const MenuPage& page) { return Ui(page.small ? 30.0f : 46.0f); }

bool AskBox(const char* id, const char* hint, std::span<char> text,
            const char* button, ImVec2 at, float wide, bool enabled) {
  ImGui::SetCursorScreenPos(at);
  ImGui::SetNextItemWidth(wide);
  const bool entered =
      TextBox(id, hint, text, ImGuiInputTextFlags_EnterReturnsTrue);
  const bool some = enabled && text[0] != '\0';
  ImGui::SetCursorScreenPos({at.x, at.y + TextBoxHeight() + Ui(10.0f)});
  return (GameButton(button, wide, false, some) || entered) && some;
}

}  // namespace nanommo
