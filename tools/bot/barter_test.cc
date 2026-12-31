#include "tools/bot/barter.h"

#include <cstdint>
#include <map>
#include <optional>

#include "gtest/gtest.h"

#include "common/content/content.h"
#include "common/content/items.h"

namespace {

constexpr uint32_t kCheap = 1;
constexpr uint32_t kDear = 2;
constexpr uint32_t kFound = 3;

const std::map<uint32_t, uint32_t>& Costs() {
  static const std::map<uint32_t, uint32_t> costs = {{kCheap, 5}, {kDear, 80}};
  return costs;
}

nanommo::items::Stack Of(uint32_t item, uint32_t count = 1) {
  nanommo::items::Stack stack;
  stack.set_item(item);
  stack.set_count(count);
  return stack;
}

nanommo::protocol::Inventory Bag() {
  nanommo::protocol::Inventory bag;
  (*bag.mutable_bag())[0] = Of(kFound);
  (*bag.mutable_bag())[1] = Of(kDear);
  (*bag.mutable_bag())[2] = Of(kCheap, 3);
  return bag;
}

}  // namespace

TEST(Barter, GivesNothingForNothing) {
  nanommo::protocol::Trade trade;
  trade.set_partner("Ada");
  EXPECT_FALSE(nanommo::Barter(Costs(), Bag(), trade));
  trade.mutable_theirs()->set_ready(true);
  trade.set_revision(4);
  const auto ready = nanommo::Barter(Costs(), Bag(), trade);
  ASSERT_TRUE(ready && ready->ready());
  EXPECT_EQ(ready->revision(), 4u);
}

TEST(Barter, GivesTheBestStackThatIsntWorthMoreThanTheirs) {
  nanommo::protocol::Trade trade;
  trade.mutable_theirs()->set_gold(20);
  auto offer = nanommo::Barter(Costs(), Bag(), trade);
  ASSERT_TRUE(offer && offer->has_offer());
  ASSERT_EQ(offer->offer().bag_size(), 1);
  EXPECT_EQ(offer->offer().bag(0), 2u);

  (*trade.mutable_theirs()->mutable_bag())[7] = Of(kDear);
  offer = nanommo::Barter(Costs(), Bag(), trade);
  ASSERT_TRUE(offer && offer->has_offer());
  EXPECT_EQ(offer->offer().bag(0), 1u);

  (*trade.mutable_yours()->mutable_bag())[1] = Of(kDear);
  EXPECT_FALSE(nanommo::Barter(Costs(), Bag(), trade));
  trade.mutable_theirs()->set_ready(true);
  offer = nanommo::Barter(Costs(), Bag(), trade);
  EXPECT_TRUE(offer && offer->ready());
}

TEST(Barter, TakesItsStackBackWhenTheyTakeTheirs) {
  nanommo::protocol::Trade trade;
  (*trade.mutable_yours()->mutable_bag())[1] = Of(kDear);
  const auto offer = nanommo::Barter(Costs(), Bag(), trade);
  ASSERT_TRUE(offer && offer->has_offer());
  EXPECT_EQ(offer->offer().bag_size(), 0);
}

TEST(Barter, MakesRoomWithWhatItHasTwice) {
  nanommo::protocol::Inventory bag;
  for (uint32_t slot = 0; slot < nanommo::kBagSlots; ++slot) {
    (*bag.mutable_bag())[slot] = Of(100 + slot);
  }
  nanommo::protocol::Trade trade;
  (*trade.mutable_theirs()->mutable_bag())[3] = Of(kFound);
  EXPECT_FALSE(nanommo::InTheWayOfTrade(bag, trade));

  for (const uint32_t slot : {4u, 9u, 20u}) {
    (*bag.mutable_bag())[slot] = Of(kFound);
  }
  (*bag.mutable_bag())[30] = Of(105);
  EXPECT_EQ(nanommo::InTheWayOfTrade(bag, trade), 20u);
  (*trade.mutable_yours()->mutable_bag())[20] = Of(kFound);
  EXPECT_FALSE(nanommo::InTheWayOfTrade(bag, trade));
  (*trade.mutable_theirs()->mutable_bag())[5] = Of(kCheap);
  EXPECT_EQ(nanommo::InTheWayOfTrade(bag, trade), 9u);

  bag.mutable_bag()->erase(9);
  EXPECT_FALSE(nanommo::InTheWayOfTrade(bag, trade));
}

TEST(Barter, KnowsWhatTheMerchantsAsk) {
  const auto content = nanommo::ReadContent(NANOMMO_CONTENT);
  ASSERT_TRUE(content.ok()) << content.status();
  EXPECT_FALSE(nanommo::Prices(content->npcs).empty());
}
