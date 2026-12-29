#include "client/platform/machine.h"

#include <string>
#include <thread>

#include "client/platform/device.h"

#ifdef __EMSCRIPTEN__
#include <cstdlib>

#include <emscripten.h>
#include <raylib.h>

// clang-format off
// Allocates the name, for free().
EM_JS(char*, PageGpu, (), {
  const gl = GLctx;
  if (!gl) {
    return stringToNewUTF8("");
  }
  const info = gl.getExtension("WEBGL_debug_renderer_info");
  const name = gl.getParameter(info ? info.UNMASKED_RENDERER_WEBGL
                                    : gl.RENDERER);
  return stringToNewUTF8(name || "");
});
EM_JS(double, PageMemory, (), { return navigator.deviceMemory || 0; });
EM_JS(int, PageCores, (), { return navigator.hardwareConcurrency || 0; });
// clang-format on
EM_JS_DEPS(nanommo_machine, "$stringToNewUTF8");
#else
#include <rlgl.h>
#endif

namespace nanommo {

namespace {

std::string Gpu() {
#ifdef __EMSCRIPTEN__
  char* name = PageGpu();
  const std::string gpu = name;
  std::free(name);
  return gpu;
#else
  // On 64-bit Windows too, which has one calling convention.
  using GetString = const unsigned char*(unsigned int);
  constexpr unsigned int kRenderer = 0x1F01;
  auto* const get =
      reinterpret_cast<GetString*>(rlGetProcAddress("glGetString"));
  const unsigned char* name = get != nullptr ? get(kRenderer) : nullptr;
  return name != nullptr ? reinterpret_cast<const char*>(name) : "";
#endif
}

float Memory() {
#ifdef __EMSCRIPTEN__
  return static_cast<float>(PageMemory());
#else
  return 0.0f;
#endif
}

// The C++ library says 1 in a page built without threads.
int Cores() {
#ifdef __EMSCRIPTEN__
  return PageCores();
#else
  return static_cast<int>(std::thread::hardware_concurrency());
#endif
}

float Density() {
#ifdef __EMSCRIPTEN__
  return GetWindowScaleDPI().x;
#else
  return 1.0f;
#endif
}

}  // namespace

Machine ThisMachine() {
  return {.gpu = Gpu(),
          .cores = Cores(),
          .memory = Memory(),
          .page = OnThePage(),
          .touch = TouchScreen(),
          .density = Density()};
}

}  // namespace nanommo
