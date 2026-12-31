#include "client/ui/told.h"

#include <cstdint>
#include <string>
#include <utility>

#include <imgui.h>
#include <imgui_internal.h>
#include "absl/strings/str_cat.h"

#include "client/platform/input.h"
#include "client/ui/ui_state.h"

namespace nanommo {

void Telling::Control(uint32_t id, ImVec2 min, ImVec2 max) {
  now_ = {.id = id, .min = min, .max = max};
}

void Telling::Words(const std::string& words) {
  if (words.empty() || !known_.insert(words).second) {
    return;
  }
  absl::StrAppend(&told_.focus, told_.focus.empty() ? "" : ", ", words);
}

bool Telling::Inside(ImVec2 at) const {
  return last_.id != 0 && at.x >= last_.min.x && at.x < last_.max.x &&
         at.y >= last_.min.y && at.y < last_.max.y;
}

Told Telling::Take() {
  Told told = std::exchange(told_, {});
  told.control = now_.id;
  const bool still = now_.id == last_.id && now_.min.x == last_.min.x &&
                     now_.min.y == last_.min.y && now_.max.x == last_.max.x &&
                     now_.max.y == last_.max.y;
  if (!still) {
    told.focus.clear();
  }
  last_ = std::exchange(now_, {});
  known_.clear();
  return told;
}

void TellControl() {
  if (Navigating() && ImGui::IsItemFocused()) {
    State().telling.Control(ImGui::GetItemID(), ImGui::GetItemRectMin(),
                            ImGui::GetItemRectMax());
  }
}

void TellWords(ImVec2 at, const std::string& words) {
  Telling& telling = State().telling;
  if (!telling.on()) {
    return;
  }
  // GetCurrentWindow() would show the window that ImGui keeps for stray items.
  const ImGuiWindow* here = ImGui::GetCurrentWindowRead();
  const ImGuiWindow* focused = ImGui::GetCurrentContext()->NavWindow;
  const bool tip = (here->Flags & ImGuiWindowFlags_Tooltip) != 0;
  if (tip || (focused != nullptr && here->RootWindow == focused->RootWindow &&
              telling.Inside(at))) {
    telling.Words(words);
  }
}

void TellAbout(const std::string& words) {
  Telling& telling = State().telling;
  if (telling.on() && ImGui::IsItemFocused()) {
    telling.Words(words);
  }
}

void TellWindow(const std::string& title) {
  if (ImGui::GetCurrentContext()->NavWindow == nullptr ||
      ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows)) {
    State().telling.told().window = title;
  }
}

void TellTalk(const std::string& words) {
  std::string& talk = State().telling.told().talk;
  absl::StrAppend(&talk, talk.empty() ? "" : " ", words);
}

void TellHint(std::string words) {
  State().telling.told().hint = std::move(words);
}

Told TakeTold() { return State().telling.Take(); }

}  // namespace nanommo
