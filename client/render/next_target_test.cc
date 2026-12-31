#include "client/render/next_target.h"

#include <cstdint>
#include <vector>

#include <raylib.h>
#include "gtest/gtest.h"

#include "client/figures/animator.h"

namespace {

using nanommo::Figure;
using nanommo::NextTarget;

Figure You() {
  Figure you;
  you.id = 1;
  you.you = true;
  return you;
}

Figure Monster(uint32_t id, float x, float z) {
  Figure monster;
  monster.id = id;
  monster.monster = true;
  monster.position = {x, 0.0f, z};
  return monster;
}

NextTarget::View Behind() {
  return {.camera = {.position = {0.0f, 3.0f, 6.0f},
                     .target = {0.0f, 1.0f, 0.0f},
                     .up = {0.0f, 1.0f, 0.0f},
                     .fovy = 60.0f,
                     .projection = CAMERA_PERSPECTIVE},
          .aspect = 16.0f / 9.0f};
}

uint32_t Picked(NextTarget& key, const std::vector<Figure>& figures, double now,
                const NextTarget::View& view = Behind()) {
  const Figure* next = key.Pick(figures, view, now);
  return next != nullptr ? next->id : 0;
}

TEST(NextTarget, GoesFromTheNearestToTheFarthestAndRoundAgain) {
  const std::vector<Figure> figures = {You(), Monster(7, 0.0f, -12.0f),
                                       Monster(8, 1.0f, -4.0f),
                                       Monster(9, -2.0f, -8.0f)};
  NextTarget key;
  double now = 0.0;
  for (const uint32_t id : {8u, 9u, 7u, 8u, 9u}) {
    EXPECT_EQ(Picked(key, figures, now += 0.5), id);
  }
}

TEST(NextTarget, KeepsTheTurnsOfThoseThatMove) {
  std::vector<Figure> figures = {You(), Monster(7, 0.0f, -4.0f),
                                 Monster(8, 0.0f, -8.0f)};
  NextTarget key;
  EXPECT_EQ(Picked(key, figures, 1.0), 7u);
  figures[1].position.z = -9.0f;
  EXPECT_EQ(Picked(key, figures, 1.5), 8u);
}

TEST(NextTarget, StartsAtTheNearestAfterAWhile) {
  const std::vector<Figure> figures = {You(), Monster(7, 0.0f, -4.0f),
                                       Monster(8, 0.0f, -8.0f)};
  NextTarget key;
  EXPECT_EQ(Picked(key, figures, 1.0), 7u);
  EXPECT_EQ(Picked(key, figures, 1.5 + NextTarget::kForgets), 7u);
}

TEST(NextTarget, LeavesOutTheDeadAndThoseOutOfSight) {
  std::vector<Figure> figures = {You(), Monster(7, 0.0f, -2.0f),
                                 Monster(8, 0.0f, 12.0f),
                                 Monster(9, 0.0f, -1.0f - NextTarget::kFar)};
  figures[1].to = nanommo::protocol::MOTION_DEAD;
  NextTarget key;
  EXPECT_EQ(Picked(key, figures, 1.0), 0u);
  figures.push_back(Monster(10, 3.0f, -6.0f));
  EXPECT_EQ(Picked(key, figures, 1.5), 10u);
  EXPECT_EQ(Picked(key, figures, 2.0), 10u);
}

TEST(NextTarget, TakesTheOtherFactionInABattle) {
  Figure friendly;
  friendly.id = 20;
  friendly.faction = 1;
  friendly.position = {0.0f, 0.0f, -2.0f};
  Figure enemy = friendly;
  enemy.id = 21;
  enemy.faction = 2;
  enemy.position.z = -5.0f;
  NextTarget key;
  NextTarget::View view = Behind();
  EXPECT_EQ(Picked(key, {You(), friendly, enemy}, 1.0, view), 0u);
  view.hostility.rival_of = 1;
  EXPECT_EQ(Picked(key, {You(), friendly, enemy}, 1.5, view), 21u);
}

TEST(OnScreen, IsWhatTheCameraLooksAt) {
  const Camera3D camera = Behind().camera;
  EXPECT_TRUE(nanommo::OnScreen(camera, 1.0f, {0.0f, 1.0f, -5.0f}));
  EXPECT_FALSE(nanommo::OnScreen(camera, 1.0f, {0.0f, 1.0f, 9.0f}));
  EXPECT_FALSE(nanommo::OnScreen(camera, 1.0f, {5.0f, 1.0f, 0.0f}));
  EXPECT_TRUE(nanommo::OnScreen(camera, 2.0f, {5.0f, 1.0f, 0.0f}));
}

}  // namespace
