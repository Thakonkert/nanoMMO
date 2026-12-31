#ifndef NANOMMO_CLIENT_UI_MEETING_H_
#define NANOMMO_CLIENT_UI_MEETING_H_

#include <cstdint>
#include <string>
#include <vector>

#include <imgui.h>
#include <raylib.h>

#include "client/figures/animator.h"

namespace nanommo {

/// Who is around the player, and the camera that shows them.
struct Company {
  const std::vector<Figure>& figures;
  Camera3D camera{};
};

/// Whether the player went too far from the NPC to go on talking.
bool WalkedAway(const Company& company, uint32_t npc);

/// Left edge of a window `width` wide that covers neither of two people, whose
/// places across the screen are `you` and `them`. To the right of both if
/// there's room, else on the side with more of it. All in pixels.
float BesideBoth(float screen, float you, float them, float width);

/// BeginPanel() for the window of an NPC. It opens beside the player and the
/// NPC, or under them on a screen that is taller than wide.
void BeginMeeting(const Company& company, uint32_t npc, const std::string& name,
                  float width, bool* open);

}  // namespace nanommo

#endif  // NANOMMO_CLIENT_UI_MEETING_H_
