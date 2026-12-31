#include "client/figures/attention.h"

#include <vector>

#include "gtest/gtest.h"

namespace {

using nanommo::Attention;
using nanommo::Figure;

Figure Person(uint32_t id, float x, float z) {
  Figure figure;
  figure.id = id;
  figure.position = {x, 0.0f, z};
  return figure;
}

Figure Smith() {
  Figure figure = Person(7, 0.0f, 0.0f);
  figure.npc = true;
  return figure;
}

// Seconds pass, and the glance of the first figure comes back.
float Pass(Attention& attention, const std::vector<Figure>& figures,
           float seconds) {
  std::vector<Figure> passing;
  for (float at = 0.0f; at < seconds; at += 0.05f) {
    passing = figures;
    attention.Update(passing, 0.05f);
  }
  return passing[0].glance;
}

TEST(Attention, TownsfolkTurnTheirHeadsAfterAPlayerWhoComesNear) {
  Attention attention;
  EXPECT_FLOAT_EQ(Pass(attention, {Smith(), Person(1, 6.0f, 6.0f)}, 2.0f),
                  0.0f);
  EXPECT_NEAR(Pass(attention, {Smith(), Person(1, 2.0f, 3.0f)}, 2.0f), 0.588f,
              0.02f);
  EXPECT_NEAR(Pass(attention, {Smith(), Person(1, -4.0f, 3.0f)}, 1.0f), -0.927f,
              0.02f);
  EXPECT_NEAR(Pass(attention, {Smith(), Person(1, -9.0f, 3.0f)}, 2.0f), 0.0f,
              0.02f);
}

TEST(Attention, NobodySeesWhoIsBehindThem) {
  Attention attention;
  EXPECT_FLOAT_EQ(Pass(attention, {Smith(), Person(1, 0.5f, -2.0f)}, 2.0f),
                  0.0f);
}

TEST(Attention, AHeadTurnsAsFarAsItsNeckAllows) {
  Attention attention;
  EXPECT_NEAR(Pass(attention, {Smith(), Person(1, 3.0f, -0.5f)}, 3.0f),
              Attention::kTurns, 0.01f);
}

TEST(Attention, ALookEndsAndComesBackForAMoment) {
  Attention attention;
  const std::vector<Figure> figures{Smith(), Person(1, 2.0f, 2.0f)};
  EXPECT_GT(Pass(attention, figures, 3.0f), 0.7f);
  EXPECT_LT(Pass(attention, figures, 5.0f), 0.05f);
  EXPECT_GT(Pass(attention, figures, 4.5f), 0.7f);
}

TEST(Attention, APlayerLooksAtTheTargetAndStopsOnTheMove) {
  Attention attention;
  Figure you = Person(1, 0.0f, 0.0f);
  you.target = 4;
  Figure wolf = Person(4, 6.0f, 8.0f);
  wolf.monster = true;
  EXPECT_NEAR(Pass(attention, {you, wolf, Person(2, -2.0f, 2.0f)}, 9.0f),
              0.643f, 0.02f);
  you.to = nanommo::protocol::MOTION_RUN;
  EXPECT_NEAR(Pass(attention, {you, wolf}, 2.0f), 0.0f, 0.02f);
}

}  // namespace
