#include <cstdint>
#include <memory>
#include <set>
#include <string>
#include <thread>
#include <vector>

#include "absl/status/status.h"
#include "absl/status/statusor.h"
#include "absl/strings/numbers.h"
#include "absl/strings/str_cat.h"
#include "gtest/gtest.h"

#include "common/protocol/nanommo.pb.h"
#include "server/login/accounts.h"
#include "server/login/characters.h"
#include "server/storage/guilds.h"
#include "server/storage/players.h"
#include "server/testing/test_services.h"
#include "server/world/inventory.h"

namespace nanommo {
namespace {

class GuildBankTest : public ::testing::Test {
 protected:
  void SetUp() override {
    database_ = testing::TestDatabase();
    redis_ = testing::TestRedis();
    if (!database_ || !redis_) {
      GTEST_SKIP() << "set NANOMMO_MYSQL_HOST and NANOMMO_REDIS_HOST to test "
                      "against MySQL and Redis";
    }
    guilds_ = std::make_unique<Guilds>(*database_, *redis_);
    players_ = std::make_unique<Players>(*database_, *redis_);
    cache_ = std::make_unique<PlayerCache>(*redis_);
    const absl::StatusOr<uint32_t> account =
        Accounts(*database_).Create(name_, "hash");
    ASSERT_TRUE(account.ok()) << account.status();
    account_ = *account;
    Characters characters(*database_);
    const absl::StatusOr<uint32_t> alice =
        characters.Create(account_, world_, name_);
    const absl::StatusOr<uint32_t> bob =
        characters.Create(account_, world_, name_ + "b");
    ASSERT_TRUE(alice.ok() && bob.ok());
    alice_ = *alice;
    bob_ = *bob;
    const absl::StatusOr<Membership> founded =
        guilds_->Create(world_, alice_, "Iron Wolves");
    ASSERT_TRUE(founded.ok()) << founded.status();
    guild_ = founded->guild;
    ASSERT_TRUE(guilds_->Invite(alice_, bob_).ok());
    ASSERT_TRUE(guilds_->Accept(bob_).ok());
    for (const uint32_t id : {alice_, bob_}) {
      Inventory bag;
      bag.AddGold(100);
      Save(id, bag);
    }
    ASSERT_TRUE(players_->Flush().ok());
    ASSERT_EQ(Total(), 200);
  }

  void TearDown() override {
    if (redis_) {
      for (const uint32_t id : {alice_, bob_}) {
        const std::string key = absl::StrCat("player:", world_, ":", id);
        EXPECT_TRUE(redis_->Command({"DEL", key}).ok());
        for (const char* set : {"players:unsaved", "players:saving",
                                "items:unsaved", "items:saving"}) {
          EXPECT_TRUE(redis_->Command({"SREM", set, key}).ok());
        }
      }
    }
    if (database_) {
      EXPECT_TRUE(database_
                      ->Run("DELETE FROM guild_gold WHERE player IN (?, ?)",
                            {absl::StrCat(alice_), absl::StrCat(bob_)})
                      .ok());
      EXPECT_TRUE(
          database_->Run("DELETE FROM guilds WHERE world = ?", {world_}).ok());
      EXPECT_TRUE(database_
                      ->Run("DELETE FROM accounts WHERE id = ?",
                            {absl::StrCat(account_)})
                      .ok());
    }
  }

  int64_t Number(const std::string& sql,
                 const std::vector<std::string>& values) {
    const absl::StatusOr<Result> read = database_->Run(sql, values);
    int64_t number = 0;
    EXPECT_TRUE(read.ok()) << read.status();
    EXPECT_TRUE(read.ok() &&
                absl::SimpleAtoi(read->rows.front().front(), &number));
    return number;
  }

  int64_t Total() {
    const std::string alice = absl::StrCat(alice_);
    const std::string bob = absl::StrCat(bob_);
    return Number(
        "SELECT CAST((SELECT COALESCE(SUM(gold), 0) FROM players WHERE world = "
        "?) + (SELECT COALESCE(SUM(gold), 0) FROM guilds WHERE world = ?) + "
        "(SELECT COALESCE(SUM(-gold), 0) FROM guild_gold WHERE settled_at IS "
        "NULL AND player IN (?, ?)) AS SIGNED)",
        {world_, world_, alice, bob});
  }

  int64_t InBank() {
    return Number("SELECT COALESCE(SUM(gold), 0) FROM guilds WHERE id = ?",
                  {absl::StrCat(guild_)});
  }

  void Save(uint32_t id, const Inventory& bag) {
    const absl::StatusOr<std::set<uint32_t>> saved =
        cache_->Save(world_, {{id, {.items_revision = bag.revision()}}},
                     {{id, bag.items()}});
    ASSERT_TRUE(saved.ok()) << saved.status();
  }

  Inventory Load(uint32_t id) {
    const absl::StatusOr<Player> player = players_->Load(world_, id);
    EXPECT_TRUE(player.ok()) << player.status();
    return player.ok() ? player->inventory : Inventory();
  }

  void Settle(uint32_t id, Inventory& bag) {
    std::vector<uint64_t> moves;
    for (const protocol::BankMove& move : bag.items().bank_moves()) {
      moves.push_back(move.id());
    }
    const absl::StatusOr<BankNews> news = guilds_->News(moves);
    ASSERT_TRUE(news.ok()) << news.status();
    for (const Payout& payout : news->payouts) {
      if (payout.player == id) {
        EXPECT_TRUE(bag.TakePayout(payout.id, payout.gold));
      }
    }
    bag.Settle(news->settled);
  }

  void Deposit(uint32_t id, uint32_t gold) {
    Inventory bag = Load(id);
    ASSERT_TRUE(bag.PutInBank(guild_, gold).ok());
    Save(id, bag);
    ASSERT_TRUE(players_->Flush().ok());
    Settle(id, bag);
    EXPECT_EQ(bag.items().bank_moves_size(), 0);
    bag.Touch();
    Save(id, bag);
  }

  std::unique_ptr<Database> database_;
  std::unique_ptr<Redis> redis_;
  std::unique_ptr<Guilds> guilds_;
  std::unique_ptr<Players> players_;
  std::unique_ptr<PlayerCache> cache_;
  const std::string name_ = testing::TestName();
  const std::string world_ = name_;
  uint32_t account_ = 0;
  uint32_t alice_ = 0;
  uint32_t bob_ = 0;
  uint32_t guild_ = 0;
};

TEST_F(GuildBankTest, ADepositArrivesOnceWithTheBagItCameFrom) {
  Inventory bag = Load(bob_);
  ASSERT_TRUE(bag.PutInBank(guild_, 60).ok());
  EXPECT_EQ(bag.gold(), 40u);
  EXPECT_FALSE(bag.PutInBank(guild_, 41).ok());
  Save(bob_, bag);
  EXPECT_EQ(InBank(), 0);
  EXPECT_EQ(Total(), 200);

  for (int flush = 0; flush < 3; ++flush) {
    ASSERT_TRUE(players_->Flush().ok());
    EXPECT_EQ(InBank(), 60);
    EXPECT_EQ(Total(), 200);
    bag = Load(bob_);
    EXPECT_EQ(bag.gold(), 40u);
    bag.Touch();
    Save(bob_, bag);
  }
  EXPECT_EQ(bag.items().bank_moves_size(), 1);
  Settle(bob_, bag);
  EXPECT_EQ(bag.items().bank_moves_size(), 0);

  const absl::StatusOr<Bank> bank = guilds_->BankOf(guild_);
  ASSERT_TRUE(bank.ok()) << bank.status();
  EXPECT_EQ(bank->gold, 60u);
  ASSERT_EQ(bank->log.size(), 1u);
  EXPECT_EQ(bank->log.front().gold, 60);
  EXPECT_EQ(bank->log.front().name, name_ + "b");
  EXPECT_GT(bank->log.front().at, 0);
}

TEST_F(GuildBankTest, AServerThatStopsLosesAndDoublesNoGold) {
  Deposit(bob_, 80);
  enum Stop { kUnpaid, kPaid, kSaved, kFlushed, kSettled };
  int64_t held = 80;
  uint32_t purse = 100;
  for (const Stop stop : {kUnpaid, kPaid, kSaved, kFlushed, kSettled}) {
    ASSERT_TRUE(guilds_->Withdraw(alice_, 10).ok());
    held -= 10;
    purse += 10;
    EXPECT_EQ(InBank(), held);
    EXPECT_EQ(Total(), 200) << stop;
    Inventory bag = Load(alice_);
    if (stop >= kPaid) {
      Settle(alice_, bag);
      EXPECT_EQ(bag.gold(), purse);
    }
    if (stop >= kSaved) {
      Save(alice_, bag);
    }
    if (stop >= kFlushed) {
      ASSERT_TRUE(players_->Flush().ok());
      EXPECT_EQ(Total(), 200) << stop;
    }
    if (stop >= kSettled) {
      Settle(alice_, bag);
      EXPECT_EQ(bag.items().bank_moves_size(), 0);
      EXPECT_EQ(bag.gold(), purse);
    }

    Inventory next = Load(alice_);
    Settle(alice_, next);
    EXPECT_EQ(next.gold(), purse) << stop;
    next.Touch();
    Save(alice_, next);
    ASSERT_TRUE(players_->Flush().ok());
    Settle(alice_, next);
    EXPECT_EQ(next.gold(), purse) << stop;
    EXPECT_EQ(Total(), 200) << stop;
    next.Touch();
    Save(alice_, next);
  }
}

TEST_F(GuildBankTest, TheLastGoldIsTakenOnce) {
  Deposit(bob_, 50);
  std::unique_ptr<Database> other = testing::TestDatabase();
  std::unique_ptr<Redis> other_redis = testing::TestRedis();
  ASSERT_TRUE(other && other_redis);
  Guilds elsewhere(*other, *other_redis);

  absl::Status here;
  absl::Status there;
  std::thread taking([&] { here = guilds_->Withdraw(alice_, 50).status(); });
  std::thread racing([&] { there = elsewhere.Withdraw(alice_, 50).status(); });
  taking.join();
  racing.join();

  EXPECT_NE(here.ok(), there.ok()) << here << " " << there;
  EXPECT_EQ((here.ok() ? there : here).message(),
            "There's 0 gold in the bank.");
  EXPECT_EQ(InBank(), 0);
  Inventory bag = Load(alice_);
  Settle(alice_, bag);
  EXPECT_EQ(bag.gold(), 150u);
  EXPECT_EQ(Total(), 200);
}

TEST_F(GuildBankTest, OnlyTheLeaderTakesGoldOut) {
  Deposit(bob_, 50);
  EXPECT_TRUE(absl::IsPermissionDenied(guilds_->Withdraw(bob_, 10).status()));
  EXPECT_TRUE(absl::IsInvalidArgument(guilds_->Withdraw(alice_, 0).status()));
  EXPECT_TRUE(
      absl::IsFailedPrecondition(guilds_->Withdraw(alice_, 51).status()));
  ASSERT_TRUE(guilds_->Leave(alice_).ok());
  EXPECT_TRUE(absl::IsNotFound(guilds_->Withdraw(alice_, 10).status()));
  EXPECT_TRUE(guilds_->Withdraw(bob_, 10).ok());
  EXPECT_EQ(InBank(), 40);
  EXPECT_EQ(Total(), 200);
}

TEST_F(GuildBankTest, DisbandingPaysTheLeader) {
  Deposit(bob_, 70);
  const absl::StatusOr<Left> ended = guilds_->Disband(alice_);
  ASSERT_TRUE(ended.ok()) << ended.status();
  EXPECT_EQ(ended->gold, 70u);
  EXPECT_EQ(Total(), 200);
  Inventory bag = Load(alice_);
  Settle(alice_, bag);
  EXPECT_EQ(bag.gold(), 170u);
}

TEST_F(GuildBankTest, TheLastMemberOutGetsTheGold) {
  Deposit(bob_, 70);
  absl::StatusOr<Left> left = guilds_->Leave(alice_);
  ASSERT_TRUE(left.ok());
  EXPECT_EQ(left->gold, 0u);
  EXPECT_EQ(InBank(), 70);
  left = guilds_->Leave(bob_);
  ASSERT_TRUE(left.ok());
  EXPECT_EQ(left->gold, 70u);
  Inventory bag = Load(bob_);
  Settle(bob_, bag);
  EXPECT_EQ(bag.gold(), 100u);
  EXPECT_EQ(Total(), 200);
}

TEST_F(GuildBankTest, ADepositComesBackFromAGuildThatHasEndedOrIsFull) {
  Inventory bag = Load(bob_);
  ASSERT_TRUE(bag.PutInBank(guild_, 30).ok());
  Save(bob_, bag);
  ASSERT_TRUE(
      database_
          ->Run("UPDATE guilds SET gold = ? WHERE id = ?",
                {absl::StrCat(Inventory::kMostGold - 29), absl::StrCat(guild_)})
          .ok());
  ASSERT_TRUE(players_->Flush().ok());
  EXPECT_EQ(InBank(), int64_t{Inventory::kMostGold} - 29);
  Settle(bob_, bag);
  EXPECT_EQ(bag.gold(), 100u);

  ASSERT_TRUE(bag.PutInBank(guild_, 30).ok());
  Save(bob_, bag);
  ASSERT_TRUE(
      database_->Run("DELETE FROM guilds WHERE id = ?", {absl::StrCat(guild_)})
          .ok());
  ASSERT_TRUE(players_->Flush().ok());
  Settle(bob_, bag);
  EXPECT_EQ(bag.gold(), 100u);
  EXPECT_EQ(Total(), 200);
}

}  // namespace
}  // namespace nanommo
