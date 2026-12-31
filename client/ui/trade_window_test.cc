#include "client/ui/trade_window.h"

#include <cstdint>
#include <deque>
#include <vector>

#include "gtest/gtest.h"

TEST(TradeWindow, AsksForAnOfferAgainInTheOrderOfTheBag) {
  nanommo::protocol::TradeSide side;
  (*side.mutable_bag())[5].set_item(3);
  (*side.mutable_bag())[2].set_item(4);
  side.set_gold(30);
  side.set_ready(true);

  const nanommo::protocol::TradeOffer offer = nanommo::OfferOf(side);
  EXPECT_EQ(std::vector<uint32_t>(offer.bag().begin(), offer.bag().end()),
            (std::vector<uint32_t>{2, 5}));
  EXPECT_EQ(offer.gold(), 30u);
}

TEST(TradeWindow, AsksAboutTheNewestRequestForHalfAMinute) {
  std::deque<nanommo::protocol::Chat> chat(3);
  chat[0].set_at(100);
  chat[0].mutable_message()->set_text(
      "$0 asks to trade. Type /trade $0 to say yes.");
  chat[0].mutable_message()->add_args()->set_name("Ada");
  chat[1] = chat[0];
  chat[1].set_at(110);
  chat[2].set_at(112);
  EXPECT_EQ(nanommo::TradeAsk(chat, 115), &chat[1]);
  EXPECT_EQ(nanommo::TradeAsk(chat, 139), &chat[1]);
  EXPECT_EQ(nanommo::TradeAsk(chat, 140), nullptr);
}
