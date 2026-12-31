#ifndef NANOMMO_CLIENT_UI_LOOKS_PALETTE_H_
#define NANOMMO_CLIENT_UI_LOOKS_PALETTE_H_

#include <cstdint>

#include <imgui.h>

namespace nanommo::looks {

/// Colors that tell things apart, in sets for players who see some of them
/// alike. A pair of the same group differs by 20 or more in CIE76 as such a
/// player sees it, see palette_test.cc.
enum class ColorSet : uint8_t {
  kUsual,
  /// Protanopia and deuteranopia.
  kRedGreen,
  /// Tritanopia.
  kBlueYellow,
};

// Names over heads, beside kOchre for you and your party and kBone for others.
/// Guildmates, and players that this one may attack.
inline constexpr ImU32 kOurSide = IM_COL32(136, 190, 232, 255);
inline constexpr ImU32 kTheirSide = IM_COL32(240, 92, 62, 255);
inline constexpr ImU32 kMonsterName = IM_COL32(235, 120, 88, 255);
inline constexpr ImU32 kNpcName = IM_COL32(178, 194, 110, 255);

// Numbers over the player.
inline constexpr ImU32 kHurt = IM_COL32(226, 74, 58, 255);
inline constexpr ImU32 kHealed = IM_COL32(150, 206, 104, 255);

// Lines of the chat and the events.
inline constexpr ImU32 kGuildSays = IM_COL32(204, 222, 184, 255);
inline constexpr ImU32 kWhispered = IM_COL32(255, 186, 158, 255);
inline constexpr ImU32 kRefused = IM_COL32(255, 130, 104, 255);

void SetColors(ColorSet set);

/// What stands for one of the colors above in the player's set. The rest stay.
ImU32 InSet(ImU32 color);

}  // namespace nanommo::looks

#endif  // NANOMMO_CLIENT_UI_LOOKS_PALETTE_H_
