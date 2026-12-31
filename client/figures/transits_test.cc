#include "client/figures/transits.h"

#include <memory>
#include <utility>
#include <vector>

#include "absl/status/statusor.h"
#include "gtest/gtest.h"

#include "client/figures/lazy_characters.h"
#include "client/platform/window.h"
#include "client/scenery/knots.h"
#include "client/scenery/weather.h"
#include "common/content/world.h"
#include "common/terrain/lands.h"
#include "common/terrain/terrain.h"

namespace {

constexpr float kFrame = 1.0f / 30.0f;

class TransitsTest : public testing::Test {
 protected:
  void SetUp() override {
    absl::StatusOr<std::unique_ptr<nanommo::Window>> window =
        nanommo::Window::Create("test", 64, 64,
                                nanommo::Window::Visibility::kHidden);
    ASSERT_TRUE(window.ok());
    window_ = *std::move(window);
    knots_ = std::make_unique<nanommo::Knots>();
    weather_ = std::make_unique<nanommo::Weather>();
    transits_.set_arrivals(true);
  }

  // Shows `figures` for `frames` frames, and returns them as drawn in the last.
  std::vector<nanommo::Figure> Show(const std::vector<nanommo::Figure>& figures,
                                    int frames = 1, float clear = 1.0f) {
    for (int frame = 0; frame < frames; ++frame) {
      std::vector<nanommo::Figure> now = figures;
      transits_.Follow(drawn_, now,
                       {.clear = clear,
                        .knots = *knots_,
                        .weather = *weather_,
                        .monsters = monsters_});
      drawn_ = std::move(now);
      transits_.Update(kFrame);
    }
    return drawn_;
  }

  std::unique_ptr<nanommo::Window> window_;
  std::unique_ptr<nanommo::Knots> knots_;
  std::unique_ptr<nanommo::Weather> weather_;
  nanommo::LazyCharacters monsters_;
  nanommo::Transits transits_;
  std::vector<nanommo::Figure> drawn_;
};

TEST_F(TransitsTest, FormsAPlayerWhoComesNearYou) {
  const nanommo::Figure you{.id = 1};
  const nanommo::Figure other{.id = 2, .position = {5.0f, 0.0f, 0.0f}};
  Show({you});

  EXPECT_EQ(Show({you, other})[1].dissolve, 1.0f);
  const float halfway = Show({you, other}, 27)[1].dissolve;
  EXPECT_GT(halfway, 0.2f);
  EXPECT_LT(halfway, 0.8f);
  EXPECT_EQ(Show({you, other}, 30)[1].dissolve, 0.0f);
}

TEST_F(TransitsTest, ShowsThoseAtOnceWhoWereThereOrWalkIntoSight) {
  const nanommo::Figure you{.id = 1};
  const nanommo::Figure near{.id = 2, .position = {5.0f, 0.0f, 0.0f}};
  const nanommo::Figure far{.id = 3, .position = {60.0f, 0.0f, 0.0f}};

  EXPECT_EQ(Show({you, near})[1].dissolve, 0.0f);
  EXPECT_EQ(Show({you, near, far})[2].dissolve, 0.0f);
}

TEST_F(TransitsTest, WaitsForTheLoadingScreenWithYou) {
  const nanommo::Figure you{.id = 1, .you = true};

  EXPECT_EQ(Show({you}, 90, 0.0f)[0].dissolve, 1.0f);
  EXPECT_EQ(Show({you}, 60)[0].dissolve, 0.0f);
}

TEST_F(TransitsTest, CrumblesAPlayerWhoLeavesWhereTheyWere) {
  const nanommo::Figure player{.id = 2, .position = {5.0f, 0.0f, 0.0f}};
  const nanommo::Figure monster{.id = 2, .monster = true};
  Show({player, monster});

  Show({}, 10);

  ASSERT_EQ(transits_.leaving().size(), 1u);
  EXPECT_FALSE(transits_.leaving()[0].monster);
  EXPECT_EQ(transits_.leaving()[0].position.x, 5.0f);
  EXPECT_GT(transits_.leaving()[0].dissolve, 0.0f);
  Show({}, 60);
  EXPECT_TRUE(transits_.leaving().empty());
}

TEST_F(TransitsTest, DrawsAPlayerWhoLeavesByAGateIntoItsKnot) {
  const nanommo::world::World world = *nanommo::ReadWorld(NANOMMO_CONTENT);
  knots_->Hang(nanommo::Terrain(1, nanommo::ShapeOf(world, 0)), 0);
  const Vector3 knot = knots_->all().front().at;
  const nanommo::Figure player{.id = 2,
                               .position = {knot.x + 1.0f, knot.y, knot.z}};
  Show({player});

  Show({}, 12);

  ASSERT_EQ(transits_.leaving().size(), 1u);
  EXPECT_LT(transits_.leaving()[0].position.x, knot.x + 1.0f);
}

}  // namespace
