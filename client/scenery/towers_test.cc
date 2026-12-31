#include "client/scenery/towers.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <iterator>
#include <map>
#include <vector>

#include <raylib.h>
#include <raymath.h>
#include "gtest/gtest.h"

#include "client/figures/animator.h"
#include "client/figures/limbs.h"
#include "client/physics/physics.h"
#include "client/render/cube.h"
#include "common/terrain/terrain.h"

namespace {
float Top(const std::vector<nanommo::Cube>& cubes, float ground) {
  float top = ground;
  for (const nanommo::Cube& cube : cubes) {
    top = std::max(top, cube.position.y + cube.size.y / 2);
  }
  return top - ground;
}

}  // namespace

TEST(Towers, AreStonesInTheirFactionsColoursAndAStumpOnceDown) {
  constexpr Color kRock{128, 120, 112, 255};
  nanommo::Figure tower{.monster = true,
                        .color = {74, 144, 226, 255},
                        .tower = true,
                        .position = {3.0f, 1.0f, 4.0f}};
  const auto pointed = [](const std::vector<nanommo::Cube>& cubes) {
    return std::ranges::count(cubes, nanommo::Shape::kTip,
                              &nanommo::Cube::shape);
  };

  const std::vector<nanommo::Cube> standing = nanommo::TowerCubes(tower, kRock);
  EXPECT_NEAR(Top(standing, 1.0f), 7.3f, 0.2f);
  EXPECT_EQ(pointed(standing), 4);
  float around = 0.0f;
  for (const nanommo::Cube& cube : standing) {
    if (cube.shape == nanommo::Shape::kTip) {
      EXPECT_EQ(cube.color.b, 226);
      around += cube.position.x - 3.0f;
    }
  }
  EXPECT_NEAR(around, 0.0f, 0.001f);

  tower.to = nanommo::protocol::MOTION_DEAD;
  const std::vector<nanommo::Cube> stump = nanommo::TowerCubes(tower, kRock);
  EXPECT_LT(Top(stump, 1.0f), 2.3f);
  EXPECT_EQ(pointed(stump), 0);
}

TEST(Towers, AreDrawnWithoutTheStonesTheyHaveLost) {
  nanommo::Figure tower{
      .monster = true, .color = {74, 144, 226, 255}, .tower = true};
  const std::vector<nanommo::TowerStone> stones =
      nanommo::TowerStones(tower.color, GRAY);
  const auto tip = std::ranges::find(stones, 75u, &nanommo::TowerStone::health);
  ASSERT_NE(tip, stones.end());
  EXPECT_EQ(tip->cube.shape, nanommo::Shape::kTip);
  const auto drawn = [&] {
    return std::ranges::count_if(
        nanommo::TowerCubes(tower, GRAY), [&](const nanommo::Cube& cube) {
          return Vector3Distance(cube.position, tip->cube.position) < 0.001f;
        });
  };
  EXPECT_EQ(drawn(), 1);

  tower.loose = {
      {.bone = static_cast<int>(std::distance(stones.begin(), tip))}};
  EXPECT_EQ(drawn(), 0);
  tower.loose[0].regrown = true;
  EXPECT_EQ(drawn(), 1);
}

TEST(Towers, StandInWholeCoursesOnTheirStumps) {
  constexpr Vector3 kFoot{0.0f, 0.0f, 0.0f};
  nanommo::Figure tower{.monster = true, .tower = true, .position = kFoot};
  const auto courses = [&] {
    std::map<float, std::vector<nanommo::Cube>> found;
    for (const nanommo::Cube& cube : nanommo::TowerCubes(tower, GRAY)) {
      if (cube.shape == nanommo::Shape::kRingStone) {
        found[cube.position.y - cube.size.y / 2].push_back(cube);
      }
    }
    return found;
  };
  EXPECT_EQ(courses().size(), 8u);
  float up = courses().begin()->first;
  for (const auto& [foot, stones] : courses()) {
    EXPECT_GE(foot, up - 0.001f);
    EXPECT_EQ(std::ssize(stones), nanommo::kRingStones);
    Vector3 middle{};
    for (const nanommo::Cube& stone : stones) {
      middle = middle + Vector3{stone.position.x, 0.0f, stone.position.z};
    }
    EXPECT_NEAR(Vector3Length(middle), 0.0f, 0.001f);
    up = foot + stones.front().size.y;
  }

  tower.to = nanommo::protocol::MOTION_DEAD;
  int whole = 0;
  for (const auto& [foot, stones] : courses()) {
    whole += std::ssize(stones) == nanommo::kRingStones ? 1 : 0;
  }
  EXPECT_EQ(whole, 4);
}

TEST(Towers, FallOffTheirStumpsAndLieAroundThem) {
  const nanommo::Terrain land(1, nanommo::IslandShape());
  nanommo::Limbs limbs;
  limbs.set_lands(std::array{&land});
  const std::vector<nanommo::TowerStone> stones =
      nanommo::TowerStones(BLUE, GRAY);
  constexpr uint32_t kTower = 7;
  limbs.LearnTower(kTower, nanommo::StonePartsOf(stones),
                   nanommo::StumpShapes());
  const auto placed = [&](const nanommo::Figure& figure, int stone) {
    return nanommo::StoneIn(figure, stones[stone]);
  };
  std::vector<nanommo::Figure> figures{{.id = 1,
                                        .monster = true,
                                        .kind = kTower,
                                        .health = 9000,
                                        .max_health = 9000,
                                        .tower = true}};
  figures[0].position.y = land.Height(0.0f, 0.0f);
  limbs.Update(figures, placed, 1.0f / 60.0f);
  EXPECT_TRUE(figures[0].loose.empty());

  figures[0].health = 0;
  figures[0].to = nanommo::protocol::MOTION_DEAD;
  figures[0].lean = 1.0f;
  figures[0].lean_yaw = PI / 2.0f;
  limbs.Update(figures, placed, 1.0f / 60.0f);
  EXPECT_EQ(std::ssize(figures[0].loose), std::ssize(stones));
  EXPECT_EQ(limbs.toppled().size(), 1u);
  for (int frame = 0; frame < 600; ++frame) {
    limbs.Update(figures, placed, 1.0f / 60.0f);
    EXPECT_TRUE(limbs.toppled().empty());
  }

  float along = 0.0f;
  float high = 0.0f;
  for (const nanommo::Loose& loose : figures[0].loose) {
    along += loose.where.at.x / static_cast<float>(stones.size());
    const float up =
        loose.where.at.y - land.Height(loose.where.at.x, loose.where.at.z);
    high = std::max(high, up);
    EXPECT_GT(up, 0.0f);
    EXPECT_LT(Vector3Distance(loose.where.at, figures[0].position), 14.0f);
  }
  EXPECT_GT(along, 1.0f);
  EXPECT_LT(high, 3.0f);
  EXPECT_EQ(limbs.physics().awake(), 0);
}
