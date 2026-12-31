#include "tools/bench/client/frame.h"

#include <chrono>

#include <raylib.h>

#include "client/render/graphics.h"
#include "client/render/postprocess.h"
#include "client/render/renderer.h"
#include "tools/bench/client/memory.h"

namespace nanommo {

double Milliseconds(std::chrono::steady_clock::duration took) {
  return std::chrono::duration<double, std::milli>(took).count();
}

FrameTime DrawFrame(Renderer& renderer, PostProcess& post,
                    const Drawing& drawing, const RenderTexture2D& picture) {
  using Clock = std::chrono::steady_clock;
  const Clock::time_point start = Clock::now();
  renderer.set_shadows(drawing.shadows);
  renderer.set_soft_light(drawing.soft_light);
  renderer.set_reflections(drawing.reflections);
  renderer.set_grass(drawing.grass);
  renderer.set_leaves(drawing.leaves);
  renderer.set_sight(drawing.sight);
  post.Begin(drawing, kBenchWidth, kBenchHeight);
  post.set_sun(renderer.camera(), renderer.atmosphere());
  post.set_aloft(renderer.Aloft());
  renderer.set_heat(post.heat());
  renderer.Draw();
  post.End();
  post.DrawOnto(picture);
  const Clock::time_point sent = Clock::now();
  FinishGpu();
  return {.main_thread = Milliseconds(sent - start),
          .whole = Milliseconds(Clock::now() - start)};
}

}  // namespace nanommo
