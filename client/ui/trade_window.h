#ifndef NANOMMO_CLIENT_UI_TRADE_WINDOW_H_
#define NANOMMO_CLIENT_UI_TRADE_WINDOW_H_

#include <cstdint>
#include <deque>
#include <optional>
#include <string>
#include <utility>

#include "common/content/items.h"
#include "common/protocol/nanommo.pb.h"

namespace nanommo {

/// The current offer as a request, to modify and send back.
protocol::TradeOffer OfferOf(const protocol::TradeSide& side);

/// The newest request to trade of the last half a minute, or nullptr.
const protocol::Chat* TradeAsk(const std::deque<protocol::Chat>& chat,
                               int64_t now);

/// A changed offer resets both confirmations. Closing cancels the trade.
class TradeWindow {
 public:
  explicit TradeWindow(const ItemTable& items) : items_(items) {}

  /// Outside a trade, asks whether to take the one that somebody proposed.
  std::optional<protocol::TradeAction> Build(
      const protocol::Trade& trade, const std::deque<protocol::Chat>& chat = {},
      int64_t now = 0);

 private:
  const ItemTable& items_;
  uint32_t gold_ = 0;
  bool typing_ = false;
  // Chat::at of the last request that was answered.
  int64_t answered_ = 0;

  std::optional<protocol::TradeAction> BuildQuestion(
      const std::deque<protocol::Chat>& chat, int64_t now);
};

}  // namespace nanommo

#endif  // NANOMMO_CLIENT_UI_TRADE_WINDOW_H_
