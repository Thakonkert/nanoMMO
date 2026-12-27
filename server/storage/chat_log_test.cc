#include "server/storage/chat_log.h"

#include <chrono>
#include <cstddef>
#include <memory>
#include <string>
#include <variant>
#include <vector>

#include "absl/status/statusor.h"
#include "absl/strings/str_cat.h"
#include "absl/time/clock.h"
#include "absl/time/time.h"
#include "gtest/gtest.h"

#include "server/testing/test_services.h"

namespace {
class ChatLogTest : public ::testing::Test {
 protected:
  void SetUp() override {
    redis_ = nanommo::testing::TestRedis();
    if (!redis_) {
      GTEST_SKIP() << "set NANOMMO_REDIS_HOST to test against Redis";
    }
  }

  void TearDown() override {
    if (redis_) {
      EXPECT_TRUE(
          redis_
              ->Command({"DEL", "chat:" + world_, "chat:" + world_ + ":guild:7",
                         "chat:" + world_ + ":live",
                         "whispers:" + world_ + ":morgan"})
              .ok());
    }
  }

  static nanommo::protocol::Chat Line(const std::string& text) {
    nanommo::protocol::Chat line;
    line.set_name("Arthur");
    line.set_text(text);
    return line;
  }

  std::unique_ptr<nanommo::Redis> redis_;
  const std::string world_ = nanommo::testing::TestName();
};

}  // namespace

TEST_F(ChatLogTest, KeepsTheLastLinesOfTheWorldAndOfEachGuild) {
  nanommo::ChatLog log(*redis_, "one");
  for (std::size_t said = 0; said < nanommo::ChatLog::kKept + 5; ++said) {
    ASSERT_TRUE(log.Keep(world_, Line(absl::StrCat(said))).ok());
  }
  ASSERT_TRUE(log.Keep(world_, Line("guild only"), 7).ok());
  const absl::StatusOr<std::vector<nanommo::protocol::Chat>> world =
      log.Earlier(world_);
  ASSERT_TRUE(world.ok()) << world.status();
  ASSERT_EQ(world->size(), nanommo::ChatLog::kKept);
  EXPECT_EQ(world->front().text(), "5");
  EXPECT_EQ(world->back().text(), absl::StrCat(nanommo::ChatLog::kKept + 4));
  const absl::StatusOr<std::vector<nanommo::protocol::Chat>> guild =
      log.Earlier(world_, 7);
  ASSERT_TRUE(guild.ok());
  ASSERT_EQ(guild->size(), 1u);
  EXPECT_EQ(guild->front().text(), "guild only");
}

TEST_F(ChatLogTest, HandsTheWhispersThatWaitedOverOnce) {
  nanommo::ChatLog log(*redis_, "one");
  ASSERT_TRUE(log.Wait(world_, "Morgan", Line("first")).ok());
  ASSERT_TRUE(log.Wait(world_, "MORGAN", Line("second")).ok());
  const absl::StatusOr<std::vector<nanommo::protocol::Chat>> waiting =
      log.TakeWaiting(world_, "morgan");
  ASSERT_TRUE(waiting.ok()) << waiting.status();
  ASSERT_EQ(waiting->size(), 2u);
  EXPECT_EQ(waiting->front().text(), "first");
  EXPECT_EQ(waiting->back().text(), "second");
  EXPECT_TRUE(log.TakeWaiting(world_, "Morgan").value().empty());
  ASSERT_TRUE(log.Wait(world_, "Morgan", Line("later")).ok());
  const absl::StatusOr<std::string> ttl =
      redis_->Command({"TTL", "whispers:" + world_ + ":morgan"});
  ASSERT_TRUE(ttl.ok());
  EXPECT_GT(std::stoll(*ttl), nanommo::ChatLog::kWhispersWait - 60);
}

TEST_F(ChatLogTest, TellsTheOtherInstancesInOrder) {
  nanommo::ChatLog one(*redis_, "one");
  nanommo::ChatLog two(*redis_, "two");
  const std::unique_ptr<nanommo::Redis> connection =
      nanommo::testing::TestRedis();
  ASSERT_NE(connection, nullptr);
  ASSERT_TRUE(one.Keep(world_, Line("before")).ok());
  nanommo::ChatNewsReader reader(*connection, world_, "two");
  ASSERT_TRUE(reader.Start().ok());

  const absl::Time until = absl::FromUnixSeconds(1800000000);
  ASSERT_TRUE(one.Keep(world_, Line("to all")).ok());
  ASSERT_TRUE(two.Keep(world_, Line("our own")).ok());
  ASSERT_TRUE(one.Keep(world_, Line("to the guild"), 7).ok());
  ASSERT_TRUE(one.Wait(world_, "Morgan", Line("psst")).ok());
  ASSERT_TRUE(one.TellMute(world_, {.id = 12, .until = until}).ok());

  const absl::StatusOr<std::vector<nanommo::ChatNewsReader::Entry>> news =
      reader.Next(std::chrono::milliseconds(100));
  ASSERT_TRUE(news.ok()) << news.status();
  ASSERT_EQ(news->size(), 4u);
  const auto* line = std::get_if<nanommo::SaidLine>(&(*news)[0].news);
  ASSERT_NE(line, nullptr);
  EXPECT_EQ(line->line.text(), "to all");
  EXPECT_EQ(line->guild, 0u);
  EXPECT_LT(absl::AbsDuration(absl::Now() - (*news)[0].told), absl::Minutes(1));
  const auto* guild = std::get_if<nanommo::SaidLine>(&(*news)[1].news);
  ASSERT_NE(guild, nullptr);
  EXPECT_EQ(guild->line.text(), "to the guild");
  EXPECT_EQ(guild->guild, 7u);
  const auto* whisper = std::get_if<nanommo::WhisperWaits>(&(*news)[2].news);
  ASSERT_NE(whisper, nullptr);
  EXPECT_EQ(whisper->name, "Morgan");
  const auto* mute = std::get_if<nanommo::MutedPlayer>(&(*news)[3].news);
  ASSERT_NE(mute, nullptr);
  EXPECT_EQ(mute->id, 12u);
  EXPECT_EQ(mute->until, until);

  EXPECT_TRUE(reader.Next(std::chrono::milliseconds(10)).value().empty());
}
