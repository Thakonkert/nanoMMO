#ifndef NANOMMO_CLIENT_PLATFORM_WINDOW_H_
#define NANOMMO_CLIENT_PLATFORM_WINDOW_H_

#include <memory>
#include <string>

#include <raylib.h>
#include <rlgl.h>
#include "absl/status/statusor.h"

#include "client/platform/frame_clock.h"

namespace nanommo {

class Window {
 public:
  /// Hidden for tests, which still need a GL context to render to textures.
  enum class Visibility { kShown, kHidden };

  static absl::StatusOr<std::unique_ptr<Window>> Create(
      const std::string& title, int width, int height,
      Visibility visibility = Visibility::kShown);
  ~Window();

  Window(const Window&) = delete;
  Window& operator=(const Window&) = delete;

  bool ShouldClose() const;

  void Close();

  /// Shows what was drawn since BeginDrawing() and waits for the next frame.
  /// A page waits for the display, and yields to the browser until then.
  void EndFrame();

  /// Frames per second at most.
  void set_rate(int rate);

  /// See FrameClock, in seconds.
  float step() const { return static_cast<float>(clock_.step()); }
  double now() const { return clock_.now(); }

 private:
  Window();

  /// Ring of vertex buffers for the flushes of two frames, up to 28 in each. A
  /// flush into a buffer that the GPU still reads waits for it.
  rlRenderBatch batch_;

  FrameClock clock_;
#ifdef __EMSCRIPTEN__
  RefreshPicker refreshes_;
#endif
  int rate_;

  bool closing_ = false;
};

}  // namespace nanommo

#endif  // NANOMMO_CLIENT_PLATFORM_WINDOW_H_
