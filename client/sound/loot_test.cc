#include "client/sound/loot.h"

#include <cstdint>

#include "absl/status/statusor.h"
#include "gtest/gtest.h"

#include "client/sound/synth.h"
#include "common/content/content.h"

namespace nanommo {
namespace {

TEST(LootSounds, GoByTheItem) {
  const absl::StatusOr<Content> content = ReadContent(NANOMMO_CONTENT);
  ASSERT_TRUE(content.ok()) << content.status();
  EXPECT_EQ(LootOf(content->items, 0), Loot::kCoins);
  int vials = 0;
  for (const auto& [id, item] : content->items.by_id) {
    const Loot loot = LootOf(content->items, id);
    EXPECT_NE(loot, Loot::kCoins) << item.name();
    if (item.has_use() && item.use().heal() > 0 && item.look().has_flask()) {
      EXPECT_EQ(loot, Loot::kVial) << item.name();
      ++vials;
    }
  }
  EXPECT_GT(vials, 0);
}

TEST(LootSounds, AreShortAndAboutAsLoud) {
  for (const Loot loot : kLoots) {
    for (uint32_t seed = 1; seed <= 8; ++seed) {
      const Samples taken = PickUp(loot, seed);
      EXPECT_LT(taken.size(), SamplesIn(0.6f));
      EXPECT_LE(Peak(taken), 0.71f);
      EXPECT_GT(Loudness(taken), -28.0f);
      EXPECT_LT(Loudness(taken), -18.0f);
    }
  }
}

}  // namespace
}  // namespace nanommo
