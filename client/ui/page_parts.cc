#include "client/ui/page_parts.h"

#include <span>
#include <string>
#include <string_view>

#include <imgui.h>

#include "client/ui/looks/dark.h"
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

float SayWithIcon(std::string_view icon, const std::string& text, ImVec2 at,
                  float wide) {
  const float size = Ui(18.0f);
  const float in = Ui(36.0f);
  ImDrawList* draw = ImGui::GetWindowDrawList();
  looks::CutOver(draw, icon, {at.x + Ui(11.0f), at.y + 0.6f * size}, Ui(22.0f),
                 looks::kAsh, looks::kDust);
  return looks::Say(draw, GetFonts().text, size, {at.x + in, at.y}, looks::kAsh,
                    text, wide - in) +
         Ui(12.0f);
}

}  // namespace nanommo
