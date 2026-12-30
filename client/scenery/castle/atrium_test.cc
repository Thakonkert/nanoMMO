#include "client/scenery/castle/atrium.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include <raylib.h>
#include <raymath.h>
#include "gtest/gtest.h"

#include "client/render/camera.h"
#include "client/scenery/castle/masonry.h"
#include "client/scenery/lobby.h"
#include "common/content/campus.h"
#include "common/content/content.h"
#include "common/terrain/lands.h"
#include "server/world/field.h"
#include "server/world/walking.h"

namespace {

class Atrium : public testing::Test {
 protected:
  static constexpr float kFloor = 10.0f;

  Atrium()
      : content_(*nanommo::ReadContent(NANOMMO_CONTENT)),
        room_(content_.campus.lobby()),
        heights_(nanommo::HeightsOf(room_, kFloor)),
        model_(nanommo::AtriumOf(content_.campus,
                                 content_.factions.begin()->second, kFloor,
                                 kFloor - 1.0f)) {}

  template <typename Visit>
  void EachCornerInside(const Visit& visit) const {
    for (const nanommo::CastleModel::Part& part : model_.parts) {
      if (!part.inside) {
        continue;
      }
      for (const nanommo::Masonry* mesh :
           {&part.works.main, &part.works.fine}) {
        for (int k = 0; k < mesh->corners(); ++k) {
          visit(mesh->At(k), mesh->NormalAt(k));
        }
      }
    }
  }

  nanommo::Content content_;
  nanommo::campus::Room room_;
  nanommo::AtriumHeights heights_;
  nanommo::CastleModel model_;
};

TEST_F(Atrium, HasNormalsAMeterLongAtFinitePlacesUnderItsCrown) {
  int bad = 0;
  EachCornerInside([&](Vector3 at, Vector3 normal) {
    bad += std::abs(Vector3Length(normal) - 1.0f) > 0.01f ||
           !std::isfinite(at.x + at.y + at.z) || at.y < kFloor - 0.12f ||
           at.y > heights_.crown + 1.0f;
  });
  EXPECT_EQ(bad, 0);
}

TEST_F(Atrium, KeepsWhatStandsInItWhereTheServerStopsPlayers) {
  const nanommo::Built built = nanommo::RoomOf(room_);
  int loose = 0;
  EachCornerInside([&](Vector3 at, Vector3 /*normal*/) {
    if (at.y < kFloor + 0.6f || at.y > kFloor + 2.4f) {
      return;
    }
    const float from_middle = std::hypot(at.x, at.z);
    const float closer = std::max(1.0f - 0.5f / from_middle, 0.0f);
    const float farther = 1.0f + 0.5f / from_middle;
    loose += !nanommo::Blocks(built, at.x, at.z) &&
             !nanommo::Blocks(built, closer * at.x, closer * at.z) &&
             !nanommo::Blocks(built, farther * at.x, farther * at.z);
  });
  EXPECT_EQ(loose, 0);
}

TEST_F(Atrium, HangsAFlagHighBetweenEachTwoColumns) {
  std::vector<Vector2> middles;
  for (uint32_t k = 0; k < room_.columns(); ++k) {
    const nanommo::Place at = nanommo::AlongWalls(
        room_.sides(),
        (static_cast<float>(k) + 0.5f) / static_cast<float>(room_.columns()));
    middles.push_back({room_.ring() * at.x, room_.ring() * at.z});
  }
  std::vector<float> lowest(middles.size(), heights_.eaves);
  EachCornerInside([&](Vector3 at, Vector3 /*normal*/) {
    for (std::size_t k = 0; k < middles.size(); ++k) {
      if (at.y > kFloor + 0.4f &&
          Vector2Distance({at.x, at.z}, middles[k]) < 2.2f) {
        lowest[k] = std::min(lowest[k], at.y);
      }
    }
  });
  for (const float low : lowest) {
    EXPECT_GT(low, kFloor + 3.5f);
    EXPECT_LT(low, heights_.eaves - 5.0f);
  }
}

TEST_F(Atrium, LeavesTheCameraTheRoomUnderTheDomeAndNoWayOut) {
  const nanommo::Terrain terrain(
      1, nanommo::ShapeOf(content_.world, nanommo::BattleLand()));
  const nanommo::Lobby lobby(content_.campus, terrain);
  const std::vector<nanommo::Bulk> bulks = lobby.Bulks();
  const Vector3 middle{0.0f, lobby.floor() + 1.5f, 0.0f};
  constexpr float kFar = 200.0f;
  for (int k = 0; k < 24; ++k) {
    const float angle = 2.0f * PI * static_cast<float>(k) / 24.0f;
    for (const float up : {0.0f, 0.3f, 0.8f}) {
      const Vector3 way =
          Vector3Normalize({std::sin(angle), up, std::cos(angle)});
      const float clear = nanommo::ClearFor(middle, way, kFar, bulks);
      const Vector3 end = Vector3Add(middle, Vector3Scale(way, clear));
      EXPECT_GT(std::hypot(end.x, end.z), room_.ring() - 3.0f);
      EXPECT_LT(std::hypot(end.x, end.z), room_.size());
    }
  }
}

}  // namespace
