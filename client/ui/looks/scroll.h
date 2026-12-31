#ifndef NANOMMO_CLIENT_UI_LOOKS_SCROLL_H_
#define NANOMMO_CLIENT_UI_LOOKS_SCROLL_H_

#include <imgui.h>

namespace nanommo::looks {

/// The mark over an NPC with a quest, an open sheet of parchment between two
/// rolls, with the sign on it in red ink.
///
/// ```
///   o==============o   roll, whose rod ends in two gilt knobs
///     |          |
///     |    !     |     sheet, which hangs forward a little
///     |          |
///   o==============o
///          ^ foot
/// ```
///
/// At a `size` of 1 it is kScrollTall pixels tall. It sways about its height
/// over `seconds`.
void DrawScroll(ImDrawList* draw, ImVec2 foot, float size, char sign,
                float seconds, float shown);

inline constexpr float kScrollTall = 62.0f;

}  // namespace nanommo::looks

#endif  // NANOMMO_CLIENT_UI_LOOKS_SCROLL_H_
