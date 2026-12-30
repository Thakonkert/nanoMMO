#ifndef NANOMMO_CLIENT_UI_LOOKS_SHADED_H_
#define NANOMMO_CLIENT_UI_LOOKS_SHADED_H_

#include <imgui.h>
#include <raylib.h>

namespace nanommo::looks {

/// Shapes of a draw list that go through a shader of ours, between two
/// callbacks.
///
/// ```
///   AddCallback(begin, &data, sizeof(data))   begin calls BeginShaded()
///   shapes                                    drawn in the batch of raylib
///   AddCallback(EndShaded)
/// ```
///
/// The shader has the uniforms
///   noise   tiling noise, four octaves of 8 to 64 cells in red, 32 in green
///   screen  height of the frame in pixels, and the pixels of a point
///   box     top left and size in points
struct Shaded {
  Shader shader;
  int noise;
  int screen;
  int box;
};

/// Needs a graphics context.
Shaded LoadShaded(const char* fragment);

/// min and max are the box in units of the display.
void BeginShaded(const Shaded& shaded, ImVec2 min, ImVec2 max);
void EndShaded(const ImDrawList* list, const ImDrawCmd* command);

}  // namespace nanommo::looks

#endif  // NANOMMO_CLIENT_UI_LOOKS_SHADED_H_
