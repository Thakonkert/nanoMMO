#ifndef NANOMMO_CLIENT_UI_LOOKS_SLAB_H_
#define NANOMMO_CLIENT_UI_LOOKS_SLAB_H_

#include <cstdint>

#include <imgui.h>

namespace nanommo::looks {

/// Charred wood with a rough edge, drawn by slab.frag. The grain depends on
/// seed. lit lights the corner of the title.
void Slab(ImDrawList* draw, ImVec2 min, ImVec2 max, uint32_t seed, float alpha,
          bool lit);

/// A place cut into a slab, with a pool of light in its middle for what lies
/// in it. lights is the share of that light.
void Hollow(ImDrawList* draw, ImVec2 min, ImVec2 max, uint32_t seed,
            float lights);

/// The red block of a main button, for text in kChalk.
void DrawMainBlock(ImDrawList* draw, ImVec2 min, ImVec2 max, uint32_t seed,
                   bool hovered);

}  // namespace nanommo::looks

#endif  // NANOMMO_CLIENT_UI_LOOKS_SLAB_H_
