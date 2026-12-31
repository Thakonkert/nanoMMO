#ifndef NANOMMO_COMMON_CONTENT_GRIP_H_
#define NANOMMO_COMMON_CONTENT_GRIP_H_

#include <cstdint>

#include "google/protobuf/map.h"

#include "common/content/items.h"
#include "common/content/items.pb.h"
#include "common/content/skills.pb.h"

namespace nanommo {

/// Items by items::Slot, as in protocol::Inventory.
using WornItems = google::protobuf::Map<uint32_t, items::Stack>;

/// TWO_HANDED or PAIR by the weapons in the two hands, or else ANY.
skills::Skill::Grip GripOf(const ItemTable& items, const WornItems& worn);

/// Whether a player with this grip can use the skill.
inline bool FitsGrip(const skills::Skill& skill, skills::Skill::Grip grip) {
  return skill.grip() == skills::Skill::ANY || skill.grip() == grip;
}

}  // namespace nanommo

#endif  // NANOMMO_COMMON_CONTENT_GRIP_H_
