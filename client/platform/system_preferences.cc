#include "client/platform/system_preferences.h"

#if defined(_WIN32)
// The build leaves out this part of windows.h, which has names of raylib.
#undef NOUSER
#include <windows.h>
#elif defined(__EMSCRIPTEN__)
#include <emscripten.h>
#elif defined(__APPLE__)
#include <objc/message.h>
#include <objc/runtime.h>
#endif

#ifdef __EMSCRIPTEN__
// clang-format off
EM_JS(int, PagePrefers, (const char* query), {
  return window.matchMedia(UTF8ToString(query)).matches ? 1 : 0;
});
// clang-format on
#endif

namespace nanommo {

#if defined(__EMSCRIPTEN__)

SystemPreferences ReadSystemPreferences() {
  return {.less_motion = PagePrefers("(prefers-reduced-motion: reduce)") != 0,
          .more_contrast = PagePrefers("(prefers-contrast: more)") != 0};
}

#elif defined(__APPLE__)

SystemPreferences ReadSystemPreferences() {
  const auto get = reinterpret_cast<id (*)(id, SEL)>(objc_msgSend);
  const auto ask = reinterpret_cast<BOOL (*)(id, SEL)>(objc_msgSend);
  const id workspace = get(reinterpret_cast<id>(objc_getClass("NSWorkspace")),
                           sel_registerName("sharedWorkspace"));
  return {
      .less_motion =
          ask(workspace,
              sel_registerName("accessibilityDisplayShouldReduceMotion")) != 0,
      .more_contrast =
          ask(workspace,
              sel_registerName("accessibilityDisplayShouldIncreaseContrast")) !=
          0,
      .screen_reader =
          ask(workspace, sel_registerName("isVoiceOverEnabled")) != 0};
}

#elif defined(_WIN32)

SystemPreferences ReadSystemPreferences() {
  BOOL animates = TRUE;
  SystemParametersInfoA(SPI_GETCLIENTAREAANIMATION, 0, &animates, 0);
  HIGHCONTRASTA contrast{};
  contrast.cbSize = sizeof(contrast);
  SystemParametersInfoA(SPI_GETHIGHCONTRAST, sizeof(contrast), &contrast, 0);
  BOOL reads = FALSE;
  SystemParametersInfoA(SPI_GETSCREENREADER, 0, &reads, 0);
  return {.less_motion = animates == FALSE,
          .more_contrast = (contrast.dwFlags & HCF_HIGHCONTRASTON) != 0,
          .screen_reader = reads != FALSE};
}

#else

SystemPreferences ReadSystemPreferences() { return {}; }

#endif

}  // namespace nanommo
