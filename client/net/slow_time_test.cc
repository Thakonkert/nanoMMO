#include "client/net/slow_time.h"

#include <chrono>
#include <cstdint>
#include <vector>

#include "gtest/gtest.h"

#include "server/world/world.h"

namespace {

using nanommo::SlowTime;

constexpr float kFrame = 1.0f / 60.0f;
constexpr int kFramesATick = 3;

nanommo::protocol::World At(int tick, nanommo::protocol::Motion motion) {
  nanommo::protocol::World world;
  world.set_you(1);
  world.set_sent(tick);
  nanommo::protocol::Player* you = world.add_players();
  you->set_id(1);
  you->set_motion(motion);
  return world;
}

/// A client at 60 frames a second, with a snapshot in one frame out of three.
class Client {
 public:
  void Run(float seconds, nanommo::protocol::Motion motion) {
    for (float time = 0.0f; time < seconds; time += kFrame) {
      now_ += kFrame;
      drawn_ += time_.Advance(kFrame);
      if (frame_++ % kFramesATick == 0) {
        newest_ = At(frame_ / kFramesATick, motion);
      }
      time_.Follow(newest_, now_);
    }
  }

  SlowTime& time() { return time_; }
  double now() const { return now_; }
  float drawn() const { return drawn_; }
  /// Snapshots between the one drawn and the newest.
  int64_t Late() const { return newest_.sent() - time_.Shown(newest_).sent(); }

 private:
  SlowTime time_;
  nanommo::protocol::World newest_;
  double now_ = 100.0;
  float drawn_ = 0.0f;
  int frame_ = 0;
};

TEST(SlowTime, RunsAtFullSpeedWhileThePlayerLives) {
  Client client;
  client.Run(2.0f, nanommo::protocol::MOTION_RUN);
  EXPECT_NEAR(client.drawn(), 2.0f, 2.0f * kFrame);
  EXPECT_EQ(client.time().behind(), 0.0);
  EXPECT_EQ(client.Late(), 0);
}

TEST(SlowTime, SlowsForThreeSecondsAsThePlayerDies) {
  Client client;
  client.Run(1.0f, nanommo::protocol::MOTION_IDLE);
  const float before = client.drawn();
  client.Run(SlowTime::kLasts, nanommo::protocol::MOTION_DEAD);
  const float moved = client.drawn() - before;
  EXPECT_GT(moved, SlowTime::kSlowest * SlowTime::kLasts);
  EXPECT_LT(moved, SlowTime::kEases * SlowTime::kLasts);
  EXPECT_NEAR(client.time().behind(), SlowTime::kLasts - moved, 3.0f * kFrame);
  // Snapshots come 20 times a second.
  EXPECT_NEAR(static_cast<double>(client.Late()), client.time().behind() * 20.0,
              2.0);
}

TEST(SlowTime, CatchesUpBeforeThePlayerCanComeBack) {
  Client client;
  client.Run(1.0f, nanommo::protocol::MOTION_IDLE);
  client.Run(
      std::chrono::duration<float>(nanommo::World::kRespawnTime).count() - 0.5f,
      nanommo::protocol::MOTION_DEAD);
  EXPECT_EQ(client.time().behind(), 0.0);
  EXPECT_EQ(client.Late(), 0);
}

TEST(SlowTime, GoesToTheNewestSnapshotAsThePlayerComesBack) {
  Client client;
  client.Run(1.0f, nanommo::protocol::MOTION_IDLE);
  client.Run(2.0f, nanommo::protocol::MOTION_DEAD);
  ASSERT_GT(client.Late(), 0);
  client.Run(3.0f * kFrame, nanommo::protocol::MOTION_IDLE);
  EXPECT_EQ(client.time().behind(), 0.0);
  EXPECT_EQ(client.Late(), 0);
}

TEST(SlowTime, StaysAtFullSpeedForAPlayerWhoJoinsDead) {
  Client client;
  client.Run(1.0f, nanommo::protocol::MOTION_DEAD);
  EXPECT_EQ(client.time().behind(), 0.0);
}

TEST(SlowTime, HoldsEventsUntilTheirSnapshotIsDrawn) {
  Client client;
  nanommo::protocol::Event blow;
  blow.set_amount(7);
  EXPECT_EQ(client.time().Due({blow}, client.now()).size(), 1u);

  client.Run(1.0f, nanommo::protocol::MOTION_IDLE);
  client.Run(1.0f, nanommo::protocol::MOTION_DEAD);
  EXPECT_TRUE(client.time().Due({blow}, client.now()).empty());
  client.Run(1.0f, nanommo::protocol::MOTION_DEAD);
  EXPECT_TRUE(client.time().Due({}, client.now()).empty());
  client.Run(2.0f, nanommo::protocol::MOTION_DEAD);
  const std::vector<nanommo::protocol::Event> due =
      client.time().Due({}, client.now());
  ASSERT_EQ(due.size(), 1u);
  EXPECT_EQ(due[0].amount(), 7u);
}

}  // namespace
