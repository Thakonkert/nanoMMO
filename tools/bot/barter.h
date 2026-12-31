#ifndef NANOMMO_TOOLS_BOT_BARTER_H_
#define NANOMMO_TOOLS_BOT_BARTER_H_

#include <cstdint>
#include <map>
#include <optional>

#include "common/content/npcs.h"
#include "common/protocol/nanommo.pb.h"

namespace nanommo {

/// In gold, by item. Items that no merchant sells are left out.
std::map<uint32_t, uint32_t> Prices(const NpcTable& npcs);

/// A bot's next step in an open trade. It gives the stack of its bag that is
/// worth the most without being worth more than what's offered to it, and is
/// ready once its partner is. nullopt while there is nothing to do.
std::optional<protocol::TradeAction> Barter(
    const std::map<uint32_t, uint32_t>& prices, const protocol::Inventory& bag,
    const protocol::Trade& trade);

}  // namespace nanommo

#endif  // NANOMMO_TOOLS_BOT_BARTER_H_
