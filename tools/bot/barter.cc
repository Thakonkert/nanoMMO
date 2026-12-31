#include "tools/bot/barter.h"

#include <algorithm>
#include <cstdint>
#include <map>
#include <optional>

#include "common/content/items.h"
#include "common/content/npcs.h"
#include "common/protocol/nanommo.pb.h"

namespace nanommo {

namespace {

/// In gold. An item without a price counts as one coin.
uint64_t Worth(const std::map<uint32_t, uint32_t>& prices,
               const items::Stack& stack) {
  const auto price = prices.find(stack.item());
  return uint64_t{std::max(stack.count(), 1u)} *
         (price == prices.end() ? 1 : price->second);
}

std::optional<uint32_t> Fair(const std::map<uint32_t, uint32_t>& prices,
                             const protocol::Inventory& bag, uint64_t most) {
  std::optional<uint32_t> best;
  uint64_t worth = 0;
  for (const auto& [slot, stack] : bag.bag()) {
    if (!prices.contains(stack.item())) {
      continue;
    }
    const uint64_t one = Worth(prices, stack);
    if (one <= most &&
        (one > worth || (one == worth && best && slot < *best))) {
      best = slot;
      worth = one;
    }
  }
  return best;
}

}  // namespace

std::map<uint32_t, uint32_t> Prices(const NpcTable& npcs) {
  std::map<uint32_t, uint32_t> prices;
  for (const auto& [id, kind] : npcs.kinds) {
    for (const npcs::Ware& ware : kind.sells()) {
      const auto [price, first] = prices.try_emplace(ware.item(), ware.price());
      price->second = std::min(price->second, ware.price());
    }
  }
  return prices;
}

std::optional<protocol::TradeAction> Barter(
    const std::map<uint32_t, uint32_t>& prices, const protocol::Inventory& bag,
    const protocol::Trade& trade) {
  uint64_t given = trade.theirs().gold();
  for (const auto& [slot, stack] : trade.theirs().bag()) {
    given += Worth(prices, stack);
  }
  const std::optional<uint32_t> fair = Fair(prices, bag, given);
  const auto& yours = trade.yours().bag();
  const bool offered =
      fair ? yours.size() == 1 && yours.contains(*fair) : yours.empty();
  protocol::TradeAction action;
  action.set_revision(trade.revision());
  if (!offered) {
    protocol::TradeOffer& offer = *action.mutable_offer();
    if (fair) {
      offer.add_bag(*fair);
    }
    return action;
  }
  if (trade.theirs().ready() && !trade.yours().ready()) {
    action.set_ready(true);
    return action;
  }
  return std::nullopt;
}

std::optional<uint32_t> InTheWayOfTrade(const protocol::Inventory& bag,
                                        const protocol::Trade& trade) {
  const int taken =
      bag.bag_size() - trade.yours().bag_size() + trade.theirs().bag_size();
  if (taken <= static_cast<int>(kBagSlots)) {
    return std::nullopt;
  }
  std::map<uint32_t, int> stacks;
  for (const auto& [slot, stack] : bag.bag()) {
    ++stacks[stack.item()];
  }
  std::optional<uint32_t> last;
  int most = 1;
  for (const auto& [slot, stack] : bag.bag()) {
    const int count = stacks.at(stack.item());
    if (!trade.yours().bag().contains(slot) &&
        (count > most || (count == most && last && slot > *last))) {
      last = slot;
      most = count;
    }
  }
  return last;
}

}  // namespace nanommo
