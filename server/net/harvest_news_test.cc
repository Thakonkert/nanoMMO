#include "server/net/harvest_news.h"

#include <chrono>
#include <cstdint>
#include <optional>

#include "gtest/gtest.h"

#include "common/protocol/harvests.h"
#include "server/world/world.h"

TEST(HarvestNews, BringsAClientUpToDate) {
  nanommo::World land;
  nanommo::Harvested& harvested = land.professions().harvested();
  harvested.Take(7, std::chrono::seconds(10));
  harvested.TakeChanges();

  std::optional<uint32_t> told;
  nanommo::SeenHarvests seen;
  std::optional<nanommo::protocol::Harvests> news =
      nanommo::HarvestNews(land, 1, harvested.TakeChanges(), told);
  ASSERT_TRUE(news);
  EXPECT_TRUE(news->fresh());
  seen.Take(*news);
  EXPECT_TRUE(seen.Gone(7));
  EXPECT_FALSE(nanommo::HarvestNews(land, 1, harvested.TakeChanges(), told));

  harvested.Take(8, std::chrono::seconds(30));
  harvested.Step(std::chrono::seconds(10));
  news = nanommo::HarvestNews(land, 1, harvested.TakeChanges(), told);
  ASSERT_TRUE(news);
  EXPECT_FALSE(news->fresh());
  seen.Take(*news);
  EXPECT_FALSE(seen.Gone(7));
  EXPECT_TRUE(seen.Gone(8));

  news = nanommo::HarvestNews(nanommo::World(), 2, {}, told);
  ASSERT_TRUE(news);
  seen.Take(*news);
  EXPECT_FALSE(seen.Gone(8));
}
