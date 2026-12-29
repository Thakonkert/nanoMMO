#include "client/platform/page_keys.h"

#include <imgui.h>

#ifdef __EMSCRIPTEN__
#include <cstdlib>
#include <string>

#include <raylib.h>

#include "client/platform/input.h"

// Defined in ports/web/library_nanommo.js.
extern "C" {
int nanommo_apple_keyboard();
void nanommo_keys_frame(int writing);
// Null without a new paste. The caller frees it.
char* nanommo_take_pasted();
void nanommo_copy(const char* text);
}
#endif

namespace nanommo {

namespace {

void Hold(ImGuiIO& io, const Modifiers& held) {
  io.AddKeyEvent(ImGuiMod_Ctrl, held.ctrl);
  io.AddKeyEvent(ImGuiMod_Shift, held.shift);
  io.AddKeyEvent(ImGuiMod_Alt, held.alt);
  io.AddKeyEvent(ImGuiMod_Super, held.super);
}

}  // namespace

void PressPaste(ImGuiIO& io, const Modifiers& held) {
  // ImGui swaps Ctrl and Cmd in its events for a Mac.
  const bool apple = io.ConfigMacOSXBehaviors;
  Hold(io, {.ctrl = !apple, .super = apple});
  io.AddKeyEvent(ImGuiKey_V, true);
  io.AddKeyEvent(ImGuiKey_V, false);
  Hold(io, held);
}

#ifdef __EMSCRIPTEN__
PageKeys::PageKeys() {
  // ImGui decides at compile time, by __APPLE__.
  ImGui::GetIO().ConfigMacOSXBehaviors = nanommo_apple_keyboard() != 0;
  ImGuiPlatformIO& platform = ImGui::GetPlatformIO();
  platform.Platform_ClipboardUserData = &pasted_;
  platform.Platform_GetClipboardTextFn = [](ImGuiContext* /*context*/) {
    return static_cast<const std::string*>(
               ImGui::GetPlatformIO().Platform_ClipboardUserData)
        ->c_str();
  };
  platform.Platform_SetClipboardTextFn =
      [](ImGuiContext* /*context*/, const char* text) { nanommo_copy(text); };
}

void PageKeys::Read() {
  nanommo_keys_frame(Writing() ? 1 : 0);
  char* text = nanommo_take_pasted();
  if (text == nullptr) {
    return;
  }
  pasted_ = text;
  std::free(text);
  PressPaste(
      ImGui::GetIO(),
      {.ctrl = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL),
       .shift = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT),
       .alt = IsKeyDown(KEY_LEFT_ALT) || IsKeyDown(KEY_RIGHT_ALT),
       .super = IsKeyDown(KEY_LEFT_SUPER) || IsKeyDown(KEY_RIGHT_SUPER)});
}
#else
PageKeys::PageKeys() = default;
void PageKeys::Read() {}
#endif

}  // namespace nanommo
