#ifndef NANOMMO_CLIENT_UI_LOOKS_DARK_H_
#define NANOMMO_CLIENT_UI_LOOKS_DARK_H_

#include <cstdint>
#include <string>
#include <string_view>

#include <imgui.h>

namespace nanommo::looks {

/// Final colors, which Reink() leaves unchanged. The blue of kSoot and kChalk
/// is one step off kInk and kBone, to tell them apart. Text needs 4.5:1 on
/// kSoot, and kDust also on kPeat, see contrast_test.cc.
inline constexpr ImU32 kSoot = IM_COL32(22, 17, 15, 255);
inline constexpr ImU32 kPeat = IM_COL32(46, 37, 31, 255);
inline constexpr ImU32 kDust = IM_COL32(166, 143, 118, 255);
inline constexpr ImU32 kAsh = IM_COL32(194, 176, 146, 255);
inline constexpr ImU32 kChalk = IM_COL32(236, 224, 199, 255);
inline constexpr ImU32 kVermilion = IM_COL32(226, 84, 56, 255);
/// The main button and the first letter of a story, and the button hovered.
inline constexpr ImU32 kBlood = IM_COL32(122, 28, 22, 255);
inline constexpr ImU32 kFreshBlood = IM_COL32(158, 38, 27, 255);
/// The foot of the light under a ready skill, and where it dies away.
inline constexpr ImU32 kFlame = IM_COL32(242, 138, 48, 255);
inline constexpr ImU32 kCoal = IM_COL32(176, 44, 16, 255);

/// For players who read badly in low contrast. Text gets 7:1 on kSoot, lines
/// get darker or lighter than what is under them, and the text of the HUD
/// stands on a solid ground.
void SetMoreContrast(bool more);
bool MoreContrast();
/// The color of a text, or with MoreContrast() a brighter one.
ImU32 Readable(ImU32 color);

/// wide is in points at scale 1.
void Hairline(ImDrawList* draw, ImVec2 from, ImVec2 to, ImU32 color,
              float wide = 1.0f);

/// shaded adds a dark border, for use over the world.
void Level(ImDrawList* draw, ImVec2 min, ImVec2 max, float share, ImU32 color,
           bool shaded = false);

/// Text with a soft shadow, for use over the world.
void WriteOver(ImDrawList* draw, ImFont* font, float size, ImVec2 at,
               ImU32 color, const std::string& text);

void CutOver(ImDrawList* draw, std::string_view icon, ImVec2 centre, float size,
             ImU32 color, ImU32 other);

void GlyphOver(ImDrawList* draw, uint32_t code, ImVec2 centre, float size,
               ImU32 color);

/// Still smoke behind HUD text, which fades out within 24 points of the box.
void Dusk(ImVec2 min, ImVec2 max, float strength);

void FadeSince(ImDrawList* draw, int vertex, float alpha);

/// Returns the text height. wrap is the line width, 0 for no wrapping.
float Say(ImDrawList* draw, ImFont* font, float size, ImVec2 at, ImU32 color,
          const std::string& text, float wrap = 0.0f);

void SayRight(ImDrawList* draw, ImFont* font, float size, ImVec2 top_right,
              ImU32 color, const std::string& text);

struct PageRow {
  bool clicked = false;
  bool hovered = false;
};
PageRow Row(const char* id, ImVec2 at, ImVec2 size, bool picked);

void DrawNick(ImDrawList* draw, ImVec2 left_middle, float tall);

/// share is the progress of the animation.
void DrawTabCut(ImDrawList* draw, ImVec2 left, float wide, float share,
                uint32_t seed);

/// Follows share, with a delay when it falls. State is kept by ImGui id.
float Trailing(const char* id, float share);

/// Called once per frame. busy makes the HUD opaque, else it fades.
void Stir(bool busy, float seconds);
/// HUD activity, 0 when quiet to 1.
float Stirred();

/// Stands in for a scroll bar. Fades the content and draws an arrow at an edge
/// that has more beyond it. A click on the arrow scrolls most of a page that
/// way, and holding it goes on. Call right before EndChild().
void ShowMore();

}  // namespace nanommo::looks

#endif  // NANOMMO_CLIENT_UI_LOOKS_DARK_H_
