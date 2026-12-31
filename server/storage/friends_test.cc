#include "server/storage/friends.h"

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "absl/status/status.h"
#include "absl/status/statusor.h"
#include "absl/strings/str_cat.h"
#include "gtest/gtest.h"

#include "server/login/accounts.h"
#include "server/login/characters.h"
#include "server/testing/test_services.h"

namespace {

class FriendsTest : public ::testing::Test {
 protected:
  void SetUp() override {
    database_ = nanommo::testing::TestDatabase();
    if (!database_) {
      GTEST_SKIP() << "set NANOMMO_MYSQL_HOST to test against MySQL";
    }
    const absl::StatusOr<uint32_t> account =
        nanommo::Accounts(*database_).Create(name_, "hash");
    ASSERT_TRUE(account.ok()) << account.status();
    account_ = *account;
    alice_ = Character(world_, "a");
    bob_ = Character(world_, "b");
    carol_ = Character(world_, "c");
  }

  void TearDown() override {
    if (database_) {
      EXPECT_TRUE(
          database_->Run("DELETE FROM accounts WHERE username = ?", {name_})
              .ok());
    }
  }

  uint32_t Character(const std::string& world, const std::string& ending) {
    const absl::StatusOr<uint32_t> id =
        nanommo::Characters(*database_).Create(account_, world, name_ + ending);
    EXPECT_TRUE(id.ok()) << id.status();
    return id.value_or(0);
  }

  std::vector<std::string> NamesOn(uint32_t player) {
    const absl::StatusOr<std::vector<nanommo::protocol::Friend>> list =
        nanommo::Friends(*database_).Of(player);
    EXPECT_TRUE(list.ok()) << list.status();
    std::vector<std::string> names;
    if (list.ok()) {
      for (const nanommo::protocol::Friend& listed : *list) {
        names.push_back(listed.name());
      }
    }
    return names;
  }

  std::unique_ptr<nanommo::Database> database_;
  const std::string name_ = nanommo::testing::TestName();
  const std::string world_ = nanommo::testing::TestName();
  uint32_t account_ = 0;
  uint32_t alice_ = 0;
  uint32_t bob_ = 0;
  uint32_t carol_ = 0;
};

TEST_F(FriendsTest, ListsThoseAddedByNameAndNobodyOnTheirLists) {
  nanommo::Friends friends(*database_);
  EXPECT_TRUE(friends.Add(alice_, carol_).ok());
  EXPECT_TRUE(friends.Add(alice_, bob_).ok());
  EXPECT_EQ(NamesOn(alice_),
            (std::vector<std::string>{name_ + "b", name_ + "c"}));
  EXPECT_TRUE(NamesOn(bob_).empty());

  EXPECT_TRUE(friends.Remove(alice_, carol_).ok());
  EXPECT_TRUE(friends.Remove(alice_, carol_).ok());
  EXPECT_EQ(NamesOn(alice_), std::vector<std::string>{name_ + "b"});
}

TEST_F(FriendsTest, TellsTheLevelOfAFriend) {
  nanommo::Friends friends(*database_);
  ASSERT_TRUE(friends.Add(alice_, bob_).ok());
  ASSERT_TRUE(database_
                  ->Run("UPDATE players SET experience = 1000000 WHERE id = ?",
                        {absl::StrCat(bob_)})
                  .ok());
  const absl::StatusOr<std::vector<nanommo::protocol::Friend>> list =
      friends.Of(alice_);
  ASSERT_TRUE(list.ok()) << list.status();
  ASSERT_EQ(list->size(), 1u);
  EXPECT_EQ(list->front().id(), bob_);
  EXPECT_GT(list->front().level(), 1u);
}

TEST_F(FriendsTest, RefusesThePlayerThemselfAndAFriendTwice) {
  nanommo::Friends friends(*database_);
  EXPECT_TRUE(absl::IsInvalidArgument(friends.Add(alice_, alice_)));
  EXPECT_TRUE(friends.Add(alice_, bob_).ok());
  EXPECT_TRUE(absl::IsAlreadyExists(friends.Add(alice_, bob_)));
  EXPECT_EQ(NamesOn(alice_).size(), 1u);
}

TEST_F(FriendsTest, RefusesMoreThanAListHolds) {
  nanommo::Friends friends(*database_);
  for (int i = 0; i < nanommo::Friends::kMost; ++i) {
    const uint32_t other = Character(absl::StrCat(world_, i), "n");
    ASSERT_TRUE(friends.Add(alice_, other).ok());
  }
  EXPECT_TRUE(absl::IsResourceExhausted(friends.Add(alice_, bob_)));
}

TEST_F(FriendsTest, ForgetsACharacterThatIsDeleted) {
  nanommo::Friends friends(*database_);
  ASSERT_TRUE(friends.Add(alice_, bob_).ok());
  ASSERT_TRUE(friends.Add(bob_, alice_).ok());
  ASSERT_TRUE(
      database_->Run("DELETE FROM players WHERE id = ?", {absl::StrCat(bob_)})
          .ok());
  EXPECT_TRUE(NamesOn(alice_).empty());
  EXPECT_TRUE(NamesOn(bob_).empty());
}

}  // namespace
