#ifndef NANOMMO_TOOLS_BOT_FACTIONS_H_
#define NANOMMO_TOOLS_BOT_FACTIONS_H_

#include <cstddef>
#include <cstdint>
#include <optional>

#include "common/content/content.h"
#include "common/protocol/nanommo.pb.h"
#include "tools/bot/quests.h"

namespace nanommo {

/// Round robin by seed. 0 if the content has no factions.
uint32_t FactionFor(const Content& content, uint32_t seed);

/// The faction `turns` places after this one.
uint32_t RivalFaction(const Content& content, uint32_t faction,
                      std::size_t turns);

/// The `turns` of RivalFaction for a member of a town's guild, 0 for the
/// faction of the followed player. `member` is a hash of the name. Each guild
/// after the first stands for a faction, and an equal share of all members
/// goes to the factions that are left.
std::size_t TurnsFor(std::size_t member, std::size_t guild, std::size_t guilds,
                     std::size_t factions);

/// Errand to the faction's herald. nullopt if there is none in this land.
std::optional<Errand> Oath(const Content& content, uint32_t faction,
                           const protocol::World& seen, int land);

/// Sent once per second, with the names.
bool Sworn(const protocol::World& seen);

}  // namespace nanommo

#endif  // NANOMMO_TOOLS_BOT_FACTIONS_H_
