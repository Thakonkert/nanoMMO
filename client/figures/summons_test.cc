#include "client/figures/summons.h"

#include <gtest/gtest.h>

TEST(Summons, FormsOnceThePetalsHaveMet) {
  const nanommo::Summons pet = nanommo::Summons::Of(7, 10.0f, false);

  EXPECT_EQ(pet.Missing(10.0f), 1.0f);
  EXPECT_LT(pet.Formed(10.2f), 0.0f);
  EXPECT_EQ(pet.Missing(10.2f), 1.0f);
  const float half =
      10.0f + nanommo::kGathering + 0.5f * nanommo::Summons::kForming;
  EXPECT_NEAR(pet.Missing(half), 0.5f, 1e-3f);
  EXPECT_EQ(pet.Missing(20.0f), 0.0f);
}

TEST(Summons, HasFormedForPlayersWhoComeIntoView) {
  EXPECT_EQ(nanommo::Summons::Of(7, 10.0f, true).Missing(10.0f), 0.0f);
}

TEST(Summons, IsGoneOnceItHasCrumbled) {
  nanommo::Summons pet = nanommo::Summons::Of(7, 0.0f, true);

  EXPECT_FALSE(pet.Gone(100.0f));
  pet.left = 100.0f;
  EXPECT_FALSE(pet.Gone(100.0f + 0.9f * nanommo::Animator::kCrumble));
  EXPECT_TRUE(pet.Gone(100.0f + 1.1f * nanommo::Animator::kCrumble));
}
