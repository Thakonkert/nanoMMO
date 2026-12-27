#include "common/terrain/lands.h"

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <optional>
#include <vector>

#include "gtest/gtest.h"

#include "common/content/content.h"
#include "common/content/continent.h"
#include "common/terrain/coordinate.h"
#include "common/terrain/tiles.h"

namespace nanommo {
namespace {

const Content& Files() {
  static const Content files = *ReadContent(NANOMMO_CONTENT);
  return files;
}

class LandsTest : public ::testing::Test {
 protected:
  void SetUp() override { Files(); }
  void TearDown() override { JoinLands(false); }
};

TEST_F(LandsTest, StandOnTheirOwnUntilTheyAreJoined) {
  EXPECT_FALSE(LandsAreJoined());
  for (int land = 0; land < std::ssize(Lands()); ++land) {
    EXPECT_FALSE(Lands()[land].joined);
    const Position at{.x = 3.0f, .z = -4.0f, .storey = 1};
    EXPECT_EQ(InWorld(land, at), at);
    EXPECT_EQ(InLand(land, at), at);
  }
}

TEST_F(LandsTest, HaveTheMiddleOfTheirTileOnceJoined) {
  const std::vector<Land> apart = Lands();
  JoinLands(true);
  ASSERT_EQ(Lands().size(), apart.size());
  for (int land = 0; land < std::ssize(Lands()); ++land) {
    const Land& joined = Lands()[land];
    const std::optional<Tile> tile = TileOf(Files().world, land);
    EXPECT_EQ(joined.name, apart[land].name);
    EXPECT_EQ(joined.seed, apart[land].seed);
    EXPECT_EQ(joined.joined, tile.has_value());
    EXPECT_EQ(joined.middle.x, tile ? tile->middle.x : 0.0f);
    EXPECT_EQ(joined.middle.z, tile ? tile->middle.z : 0.0f);
    const Position at{.x = 1.234f, .z = -56.789f, .storey = 2, .height = 0.5f};
    EXPECT_EQ(InLand(land, InWorld(land, at)), at);
  }
}

TEST_F(LandsTest, KeepTheirGatesOnceJoined) {
  const std::vector<Gate> apart = Gates();
  JoinLands(true);
  ASSERT_EQ(Gates().size(), apart.size());
  for (const Gate& gate : apart) {
    const Gate* kept = GateBetween(gate.land, gate.to);
    ASSERT_NE(kept, nullptr);
    EXPECT_EQ(PositionOf(kept->place),
              InWorld(gate.land, PositionOf(gate.place)));
    EXPECT_EQ(Twin(*kept).to, gate.land);
    const Position arrival = PositionOf(Arrival(*kept, 0.0f));
    JoinLands(false);
    const Position before = PositionOf(Arrival(gate, 0.0f));
    JoinLands(true);
    EXPECT_EQ(InLand(gate.to, arrival), before);
  }
}

TEST_F(LandsTest, KeepTheTableThatSomeoneReads) {
  const std::vector<Land>& apart = Lands();
  JoinLands(true);
  EXPECT_NE(&Lands(), &apart);
  EXPECT_FALSE(apart.front().joined);
  JoinLands(false);
  EXPECT_EQ(&Lands(), &apart);
}

}  // namespace
}  // namespace nanommo
