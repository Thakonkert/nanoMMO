#ifndef NANOMMO_TOOLS_BENCH_CLIENT_FRAME_H_
#define NANOMMO_TOOLS_BENCH_CLIENT_FRAME_H_

#include <chrono>

#include <raylib.h>

#include "client/render/graphics.h"
#include "client/render/postprocess.h"
#include "client/render/renderer.h"

namespace nanommo {

/// Pixels of the pictures that the benchmarks draw.
inline constexpr int kBenchWidth = 1920;
inline constexpr int kBenchHeight = 1080;

double Milliseconds(std::chrono::steady_clock::duration took);

/// Milliseconds.
struct FrameTime {
  /// Until the last call to OpenGL returned.
  double main_thread = 0.0;
  /// Until the GPU was done as well.
  double whole = 0.0;
};

/// Draws a frame of the world as App::Draw() does, without the interface, and
/// waits for the GPU.
FrameTime DrawFrame(Renderer& renderer, PostProcess& post,
                    const Drawing& drawing, const RenderTexture2D& picture);

}  // namespace nanommo

#endif  // NANOMMO_TOOLS_BENCH_CLIENT_FRAME_H_
