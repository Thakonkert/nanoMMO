#include "server/world/cells.h"

#include <algorithm>
#include <cstdint>
#include <map>
#include <vector>

#include "gtest/gtest.h"

#include "server/world/world.h"

TEST(Cells, AreNearWithinTwoOfEachOther) {
  const nanommo::Cell here = nanommo::CellOf(5.0f, 5.0f);
  EXPECT_TRUE(nanommo::Near(here, here));
  EXPECT_TRUE(nanommo::Near(here, nanommo::CellOf(60.0f, -40.0f)));
  EXPECT_FALSE(nanommo::Near(here, nanommo::CellOf(200.0f, 5.0f)));
}

TEST(Cells, FindsTheIdsInACellAndTheEightRoundIt) {
  const std::map<uint32_t, nanommo::Player> players = {
      {1, {.x = 31.0f, .z = 5.0f}},
      {2, {.x = 33.0f, .z = 5.0f}},
      {3, {.x = -20.0f, .z = 40.0f}},
      {4, {.x = 70.0f, .z = 5.0f}},
  };
  const nanommo::Cells cells = nanommo::CellsOf(players);

  std::vector<uint32_t> around =
      nanommo::Around(cells, nanommo::CellOf(31.0f, 5.0f));
  std::ranges::sort(around);
  EXPECT_EQ(around, (std::vector<uint32_t>{1, 2, 3}));
  around = nanommo::Around(cells, nanommo::CellOf(33.0f, 5.0f));
  std::ranges::sort(around);
  EXPECT_EQ(around, (std::vector<uint32_t>{1, 2, 4}));
}
