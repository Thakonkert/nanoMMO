#ifndef NANOMMO_SERVER_NET_HARVEST_NEWS_H_
#define NANOMMO_SERVER_NET_HARVEST_NEWS_H_

#include <cstdint>
#include <optional>
#include <span>

#include "common/protocol/nanommo.pb.h"
#include "server/world/harvested.h"
#include "server/world/world.h"

namespace nanommo {

/// Brings a client in `copy` up to date with the harvested nodes of the whole
/// land, which take a few bytes each. nullopt if it is already. `told` is the
/// copy that it was last told of.
std::optional<protocol::Harvests> HarvestNews(
    const World& land, uint32_t copy, std::span<const HarvestChange> changes,
    std::optional<uint32_t>& told);

}  // namespace nanommo

#endif  // NANOMMO_SERVER_NET_HARVEST_NEWS_H_
