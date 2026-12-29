#include "client/platform/full_screen.h"

#include <cstdint>
#include <optional>

#if defined(__EMSCRIPTEN__)
#include <emscripten.h>
#elif defined(__APPLE__)
#include <objc/message.h>
#include <objc/runtime.h>

#include <raylib.h>
#elif !defined(__ANDROID__)
#include <raylib.h>
#endif

#ifdef __EMSCRIPTEN__
// The whole document goes full screen, as the text bar is beside the canvas.
// With the key locked, Escape opens the menu, and holding it leaves the mode.
// clang-format off
EM_JS(int, PageCanFill, (), {
  return document.fullscreenEnabled ? 1 : 0;
});
EM_JS(int, PageFills, (), {
  return document.fullscreenElement ? 1 : 0;
});
EM_JS(void, FillPage, (int fill), {
  const done = fill
    ? document.documentElement.requestFullscreen({navigationUI: "hide"})
    : document.exitFullscreen();
  done.then(() => fill && navigator.keyboard && navigator.keyboard.lock &&
                  navigator.keyboard.lock(["Escape"]))
      .catch((error) => console.warn("full screen: " + error.message));
});
// clang-format on
#endif

namespace nanommo {

namespace {

// Seconds. macOS slides a window over for about one.
constexpr double kPatience = 3.0;

#if defined(__APPLE__) && !defined(__EMSCRIPTEN__)
// NSWindowStyleMaskFullScreen.
constexpr uint64_t kFullScreenMask = uint64_t{1} << 14;
#endif

}  // namespace

#if defined(__EMSCRIPTEN__)

bool CanFillScreen() { return PageCanFill() != 0; }

bool FillsScreen() { return PageFills() != 0; }

void FillScreen(bool fill) {
  if (fill != FillsScreen()) {
    FillPage(fill ? 1 : 0);
  }
}

#elif defined(__ANDROID__)

bool CanFillScreen() { return false; }

bool FillsScreen() { return true; }

void FillScreen(bool /*fill*/) {}

#elif defined(__APPLE__)

// raylib's ToggleFullscreen() counts the mouse in other pixels than the screen
// on a Retina display. This is what the green button does.
bool CanFillScreen() { return true; }

bool FillsScreen() {
  const auto mask = reinterpret_cast<uint64_t (*)(id, SEL)>(objc_msgSend);
  return (mask(static_cast<id>(GetWindowHandle()),
               sel_registerName("styleMask")) &
          kFullScreenMask) != 0;
}

void FillScreen(bool fill) {
  if (fill == FillsScreen()) {
    return;
  }
  const auto toggle = reinterpret_cast<void (*)(id, SEL, id)>(objc_msgSend);
  toggle(static_cast<id>(GetWindowHandle()),
         sel_registerName("toggleFullScreen:"), nullptr);
}

#else

bool CanFillScreen() { return true; }

bool FillsScreen() { return IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE); }

void FillScreen(bool fill) {
  if (fill != FillsScreen()) {
    ToggleBorderlessWindowed();
  }
}

#endif

std::optional<bool> FullScreenSetting::Follow(bool& wanted, bool fills,
                                              double now) {
  if (wanted != wanted_) {
    wanted_ = wanted;
    fills_ = fills;
    if (wanted == fills) {
      asked_at_.reset();
      return std::nullopt;
    }
    asked_at_ = now;
    return wanted;
  }
  const bool changed = fills != fills_;
  fills_ = fills;
  if (fills == wanted) {
    asked_at_.reset();
  } else if (changed || !asked_at_ || now - *asked_at_ > kPatience) {
    asked_at_.reset();
    wanted = wanted_ = fills;
  }
  return std::nullopt;
}

}  // namespace nanommo
