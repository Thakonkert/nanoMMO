#include "server/world/parties.h"

#include <chrono>
#include <cstdint>
#include <numeric>
#include <vector>

#include <gtest/gtest.h>
#include "absl/status/status.h"
#include "absl/status/statusor.h"

namespace {

constexpr uint32_t kAnna = 1;
constexpr uint32_t kBen = 2;
constexpr uint32_t kCleo = 3;

const nanommo::Parties::Time kNow{std::chrono::hours{1}};

TEST(Parties, AcceptingJoinsTheInviter) {
  nanommo::Parties parties;
  ASSERT_TRUE(parties.Invite(kAnna, kBen, kNow).ok());
  const absl::StatusOr<uint32_t> party = parties.Accept(kBen, kNow);
  ASSERT_TRUE(party.ok());
  EXPECT_EQ(parties.Of(kAnna), *party);
  EXPECT_EQ(parties.Of(kBen), *party);
}

TEST(Parties, AnInvitationEndsWhenTheInviterJoinsAnotherParty) {
  nanommo::Parties parties;
  ASSERT_TRUE(parties.Invite(kAnna, kBen, kNow).ok());
  ASSERT_TRUE(parties.Invite(kCleo, kAnna, kNow).ok());
  ASSERT_TRUE(parties.Accept(kAnna, kNow).ok());
  EXPECT_TRUE(absl::IsNotFound(parties.Accept(kBen, kNow).status()));
  EXPECT_EQ(parties.Of(kBen), 0u);
}

TEST(Parties, AnInvitationWaitsForThePlayerToLeaveTheirParty) {
  nanommo::Parties parties;
  parties.Start(kBen);
  ASSERT_TRUE(parties.Invite(kAnna, kBen, kNow).ok());
  EXPECT_TRUE(absl::IsFailedPrecondition(parties.Accept(kBen, kNow).status()));
  parties.Leave(kBen);
  EXPECT_TRUE(parties.Accept(kBen, kNow).ok());
}

constexpr uint32_t kDungeon = 7;

TEST(Parties, PlayersWhoShareADungeonAreInOnePartyUntilItCloses) {
  nanommo::Parties parties;
  parties.Share(kDungeon, std::vector{kAnna});
  EXPECT_EQ(parties.Of(kAnna), 0u);

  parties.Share(kDungeon, std::vector{kBen, kAnna});
  parties.Share(kDungeon, std::vector{kAnna, kBen, kCleo});
  const uint32_t party = parties.Of(kBen);
  ASSERT_NE(party, 0u);
  EXPECT_EQ(parties.all().at(party).members, (std::vector{kBen, kAnna, kCleo}));

  EXPECT_TRUE(parties.Finished({kDungeon}).empty());
  EXPECT_EQ(parties.Finished({}), (std::vector{kAnna, kBen, kCleo}));
  for (const uint32_t player : {kAnna, kBen, kCleo}) {
    parties.Leave(player);
  }
  EXPECT_TRUE(parties.all().empty());
  EXPECT_TRUE(parties.Finished({}).empty());
}

TEST(Parties, ADungeonAddsToAPartyThatOutlastsIt) {
  nanommo::Parties parties;
  ASSERT_TRUE(parties.Invite(kAnna, kBen, kNow).ok());
  ASSERT_TRUE(parties.Accept(kBen, kNow).ok());
  parties.Share(kDungeon, std::vector{kCleo, kBen});
  EXPECT_EQ(parties.Of(kCleo), parties.Of(kAnna));
  EXPECT_TRUE(parties.Shares(kCleo));
  EXPECT_FALSE(parties.Shares(kBen));
  EXPECT_EQ(parties.Finished({}), std::vector{kCleo});
}

TEST(Parties, WhoeverLeavesAPartyInADungeonStaysOutOfItThere) {
  nanommo::Parties parties;
  const std::vector<uint32_t> inside{kAnna, kBen, kCleo};
  parties.Share(kDungeon, inside);
  parties.StayOut(kCleo, kDungeon);
  parties.Leave(kCleo);
  parties.Share(kDungeon, inside);
  EXPECT_EQ(parties.Of(kCleo), 0u);
  EXPECT_NE(parties.Of(kAnna), 0u);

  parties.Finished({});
  parties.Share(kDungeon + 1, inside);
  EXPECT_EQ(parties.Of(kCleo), parties.Of(kAnna));
}

TEST(Parties, ADungeonFillsOneParty) {
  nanommo::Parties parties;
  std::vector<uint32_t> crowd(nanommo::kMaxParty + 5);
  std::iota(crowd.begin(), crowd.end(), 1u);
  parties.Share(kDungeon, crowd);
  parties.Share(kDungeon, crowd);
  ASSERT_EQ(parties.all().size(), 1u);
  EXPECT_EQ(parties.all().begin()->second.members.size(), nanommo::kMaxParty);
  EXPECT_EQ(parties.Of(crowd.back()), 0u);
}

constexpr uint32_t kGuild = 5;

// As PartyService::MusterGuilds().
void Muster(nanommo::Parties& parties, const std::vector<uint32_t>& members) {
  for (const uint32_t player : parties.Called(kGuild, members)) {
    parties.Leave(player);
    parties.Muster(kGuild, player);
  }
}

TEST(Parties, AGuildAtWarIsInOnePartyUntilTheWarIsOver) {
  nanommo::Parties parties;
  Muster(parties, {kBen});
  EXPECT_EQ(parties.Of(kBen), 0u);

  Muster(parties, {kBen, kAnna});
  Muster(parties, {kAnna, kBen, kCleo});
  const uint32_t party = parties.Of(kBen);
  ASSERT_NE(party, 0u);
  EXPECT_EQ(parties.all().at(party).members, (std::vector{kBen, kAnna, kCleo}));
  EXPECT_TRUE(parties.Called(kGuild, std::vector{kAnna, kBen, kCleo}).empty());

  EXPECT_TRUE(parties.Discharged({kGuild}).empty());
  EXPECT_EQ(parties.Discharged({}), (std::vector{kAnna, kBen, kCleo}));
  for (const uint32_t player : {kAnna, kBen, kCleo}) {
    parties.Leave(player);
  }
  EXPECT_TRUE(parties.all().empty());
  EXPECT_TRUE(parties.Discharged({}).empty());
}

TEST(Parties, AWarTakesMembersOutOfThePartyTheyWereIn) {
  constexpr uint32_t kDora = 4;
  nanommo::Parties parties;
  ASSERT_TRUE(parties.Invite(kAnna, kDora, kNow).ok());
  ASSERT_TRUE(parties.Accept(kDora, kNow).ok());
  Muster(parties, {kAnna, kBen});
  EXPECT_EQ(parties.Of(kAnna), parties.Of(kBen));
  EXPECT_EQ(parties.Of(kDora), 0u);
}

TEST(Parties, WhoeverLeavesThePartyOfAWarStaysOutOfItUntilTheNext) {
  nanommo::Parties parties;
  const std::vector<uint32_t> members{kAnna, kBen, kCleo};
  Muster(parties, members);
  parties.StayHome(kCleo, kGuild);
  parties.Leave(kCleo);
  Muster(parties, members);
  EXPECT_EQ(parties.Of(kCleo), 0u);
  EXPECT_NE(parties.Of(kAnna), 0u);

  for (const uint32_t player : parties.Discharged({})) {
    parties.Leave(player);
  }
  Muster(parties, members);
  EXPECT_EQ(parties.Of(kCleo), parties.Of(kAnna));
}

TEST(Parties, AnEnemyInTheSameDungeonStaysOutOfThePartyOfAWar) {
  nanommo::Parties parties;
  Muster(parties, {kAnna, kBen});
  parties.Share(kDungeon, std::vector{kAnna, kCleo});
  EXPECT_EQ(parties.Of(kCleo), 0u);
}

TEST(Parties, AWarFillsOnePartyWithTheFirstOfTheGuild) {
  nanommo::Parties parties;
  std::vector<uint32_t> crowd(nanommo::kMaxParty + 5);
  std::iota(crowd.begin(), crowd.end(), 1u);
  Muster(parties, crowd);
  Muster(parties, crowd);
  ASSERT_EQ(parties.all().size(), 1u);
  EXPECT_EQ(parties.all().begin()->second.members.size(), nanommo::kMaxParty);
  EXPECT_NE(parties.Of(crowd.front()), 0u);
  EXPECT_EQ(parties.Of(crowd.back()), 0u);

  parties.Leave(crowd.front());
  EXPECT_EQ(parties.Called(kGuild, crowd), std::vector{crowd.front()});
}

}  // namespace
