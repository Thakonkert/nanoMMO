#ifndef NANOMMO_COMMON_CONTENT_FACTIONS_H_
#define NANOMMO_COMMON_CONTENT_FACTIONS_H_

#include <cstdint>
#include <map>
#include <string_view>
#include <vector>

#include "absl/status/statusor.h"

#include "common/content/factions.pb.h"
#include "common/content/items.h"

namespace nanommo {

/// Keyed by id.
absl::StatusOr<std::map<uint32_t, factions::Faction>> ParseFactions(
    std::string_view text);

/// The faction whose herald is of this NPC kind, or nullptr.
const factions::Faction* HeraldOf(
    const std::map<uint32_t, factions::Faction>& factions, uint32_t kind);

/// What a player is seen in who waits for a battle. The uniform takes the place
/// of all clothes, and leaves what is in the hands, the pet and the mount.
std::vector<uint32_t> InUniform(const factions::Faction& faction,
                                const ItemTable& items,
                                std::vector<uint32_t> wearing);

/// Of the slots that a uniform takes the place of.
bool IsClothing(items::Slot slot);

}  // namespace nanommo

#endif  // NANOMMO_COMMON_CONTENT_FACTIONS_H_
