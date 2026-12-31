#include "client/figures/barrier_shards.h"

#include "gtest/gtest.h"

using nanommo::BarrierShards;

TEST(BarrierShards, LosesShardsWithItsHealthAndKeepsOneToTheEnd) {
  EXPECT_EQ(BarrierShards::Left(2400, 2400), BarrierShards::kShards);
  EXPECT_EQ(BarrierShards::Left(1200, 2400), BarrierShards::kShards / 2);
  EXPECT_EQ(BarrierShards::Left(1, 2400), 1);
  EXPECT_EQ(BarrierShards::Left(0, 2400), 0);
}
