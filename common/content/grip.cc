#include "common/content/grip.h"

#include <cstdint>

namespace nanommo {

namespace {

// nullptr without a weapon in the slot.
const items::Item* WeaponIn(items::Slot slot, const ItemTable& items,
                            const WornItems& worn) {
  const auto stack = worn.find(static_cast<uint32_t>(slot));
  if (stack == worn.end()) {
    return nullptr;
  }
  const auto item = items.by_id.find(stack->second.item());
  return item != items.by_id.end() && item->second.has_weapon() ? &item->second
                                                                : nullptr;
}

}  // namespace

skills::Skill::Grip GripOf(const ItemTable& items, const WornItems& worn) {
  const items::Item* main = WeaponIn(items::SLOT_MAIN_HAND, items, worn);
  if (main == nullptr) {
    return skills::Skill::ANY;
  }
  if (main->equip().two_handed()) {
    return skills::Skill::TWO_HANDED;
  }
  return WeaponIn(items::SLOT_OFF_HAND, items, worn) != nullptr
             ? skills::Skill::PAIR
             : skills::Skill::ANY;
}

}  // namespace nanommo
