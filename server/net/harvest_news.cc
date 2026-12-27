#include "server/net/harvest_news.h"

#include <cstdint>
#include <optional>
#include <span>

namespace nanommo {

std::optional<protocol::Harvests> HarvestNews(
    const World& land, uint32_t copy, std::span<const HarvestChange> changes,
    std::optional<uint32_t>& told) {
  protocol::Harvests news;
  if (told != copy) {
    told = copy;
    news.set_fresh(true);
    for (const auto& [node, back] : land.professions().harvested().all()) {
      news.add_gone(node);
    }
    return news;
  }
  if (changes.empty()) {
    return std::nullopt;
  }
  for (const HarvestChange& change : changes) {
    if (change.gone) {
      news.add_gone(change.node);
    } else {
      news.add_back(change.node);
    }
  }
  return news;
}

}  // namespace nanommo
