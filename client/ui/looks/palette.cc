#include "client/ui/looks/palette.h"

#include <array>

#include <imgui.h>

#include "client/ui/ui_state.h"

namespace nanommo::looks {

namespace {

struct Stand {
  ImU32 usual;
  ImU32 red_green;
  ImU32 blue_yellow;
};

constexpr std::array<Stand, 8> kStands = {{
    {kTheirSide, IM_COL32(206, 98, 74, 255), IM_COL32(240, 78, 64, 255)},
    {kMonsterName, IM_COL32(248, 236, 84, 255), IM_COL32(196, 130, 236, 255)},
    {kNpcName, IM_COL32(152, 132, 240, 255), IM_COL32(140, 172, 96, 255)},
    {kHurt, IM_COL32(214, 92, 56, 255), kHurt},
    {kHealed, IM_COL32(120, 176, 255, 255), IM_COL32(110, 206, 130, 255)},
    {kGuildSays, kOurSide, IM_COL32(130, 206, 120, 255)},
    {kWhispered, IM_COL32(244, 214, 84, 255), IM_COL32(250, 150, 190, 255)},
    {kRefused, IM_COL32(236, 120, 70, 255), IM_COL32(240, 96, 76, 255)},
}};

}  // namespace

void SetColors(ColorSet set) { State().colors = set; }

ImU32 InSet(ImU32 color) {
  const ColorSet set = State().colors;
  if (set == ColorSet::kUsual) {
    return color;
  }
  for (const Stand& stand : kStands) {
    if (stand.usual == (color | IM_COL32_A_MASK)) {
      const ImU32 to =
          set == ColorSet::kRedGreen ? stand.red_green : stand.blue_yellow;
      return (to & ~IM_COL32_A_MASK) | (color & IM_COL32_A_MASK);
    }
  }
  return color;
}

}  // namespace nanommo::looks
