#ifndef NANOMMO_CLIENT_SOUND_LOOT_H_
#define NANOMMO_CLIENT_SOUND_LOOT_H_

#include <array>
#include <cstdint>

#include "client/sound/synth.h"
#include "common/content/items.h"

namespace nanommo {

/// What goes into the bag, by its sound.
enum class Loot { kOther, kVial, kCoins };

constexpr std::array<Loot, 3> kLoots = {Loot::kOther, Loot::kVial,
                                        Loot::kCoins};

/// `item` is an Items.items id, or 0 for coins.
Loot LootOf(const ItemTable& items, uint32_t item);

/// Loot that lands in a leather pouch. Each seed gives another take.
Samples PickUp(Loot loot, uint32_t seed);

}  // namespace nanommo

#endif  // NANOMMO_CLIENT_SOUND_LOOT_H_
