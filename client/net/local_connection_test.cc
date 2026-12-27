#include "client/net/local_connection.h"

#include <chrono>
#include <thread>

#include "gtest/gtest.h"

#include "common/content/content.h"
#include "common/terrain/lands.h"

namespace {
using nanommo::InWorld;
using nanommo::LandNamed;
using nanommo::LocalConnection;
namespace protocol = nanommo::protocol;

const nanommo::Content& GamesContent() {
  static const nanommo::Content content =
      *nanommo::ReadContent(NANOMMO_CONTENT);
  return content;
}

class LocalConnectionTest : public testing::Test {
 protected:
  ~LocalConnectionTest() override { nanommo::JoinLands(false); }

  /// Polls until the world has moved on by `ticks`.
  static void Run(LocalConnection& link, int ticks) {
    for (int tick = 0; tick < ticks; ++tick) {
      std::this_thread::sleep_for(std::chrono::milliseconds(50));
      link.Poll();
    }
  }
};

TEST_F(LocalConnectionTest, HasALandAloneAroundItsMiddle) {
  const int ashlands = LandNamed("Ashlands");
  LocalConnection link(GamesContent(), "Ada", ashlands);
  Run(link, 2);
  EXPECT_FALSE(link.world().joined());
  EXPECT_EQ(link.world().land(), ashlands);
}

TEST_F(LocalConnectionTest, HasTheJoinedLandsAroundOneAnother) {
  const int ashlands = LandNamed("Ashlands");
  LocalConnection link(GamesContent(), "Ada", ashlands, true);
  Run(link, 2);
  const protocol::World& world = link.world();
  EXPECT_TRUE(world.joined());
  EXPECT_EQ(world.land(), ashlands);
  EXPECT_GT(InWorld(ashlands, {}).z, 400.0f);
}

TEST_F(LocalConnectionTest, LeavesTheCryptApart) {
  const int crypt = LandNamed("Crypt");
  LocalConnection link(GamesContent(), "Ada", crypt, true);
  Run(link, 2);
  EXPECT_FALSE(link.world().joined());
  EXPECT_EQ(link.world().land(), crypt);
}
}  // namespace
