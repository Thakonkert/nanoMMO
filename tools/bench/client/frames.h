#ifndef NANOMMO_TOOLS_BENCH_CLIENT_FRAMES_H_
#define NANOMMO_TOOLS_BENCH_CLIENT_FRAMES_H_

#include <cstdint>

#include "common/content/content.h"

namespace nanommo {

/// Prints the time of a frame as tables for docs/performance.md, for each land
/// at each quality, and with a growing crowd in the town. `frames` is for one
/// land at one quality. Needs an OpenGL context.
void MeasureFrames(const Content& content, uint32_t seed, int frames);

}  // namespace nanommo

#endif  // NANOMMO_TOOLS_BENCH_CLIENT_FRAMES_H_
