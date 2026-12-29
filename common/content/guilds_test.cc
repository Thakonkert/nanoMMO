#include "common/content/guilds.h"

#include "absl/status/status.h"
#include "gtest/gtest.h"

TEST(Guilds, ReadsTheFoundingPrice) {
  const absl::StatusOr<nanommo::guilds::Guilds> rules =
      nanommo::ParseGuilds("founding_gold: 500");
  ASSERT_TRUE(rules.ok()) << rules.status();
  EXPECT_EQ(rules->founding_gold(), 500u);
}

TEST(Guilds, RefusesNoFoundingPrice) {
  EXPECT_TRUE(absl::IsInvalidArgument(nanommo::ParseGuilds("").status()));
  EXPECT_TRUE(absl::IsInvalidArgument(
      nanommo::ParseGuilds("founding_gold: 0").status()));
}

TEST(Guilds, RefusesAnUnknownField) {
  EXPECT_TRUE(absl::IsInvalidArgument(
      nanommo::ParseGuilds("guild_founding_gold: 500").status()));
}
