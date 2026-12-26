#include "client/platform/frame_clock.h"

#include <algorithm>
#include <cmath>
#include <tuple>
#include <vector>

#include "gtest/gtest.h"

namespace {

constexpr double kPeriod = 1.0 / 60.0;

double Frame(nanommo::FrameClock& clock, double began, double work,
             double late = 0.0) {
  const double ready = began + work;
  const double at = clock.ShowAt(ready);
  const double shown = at > ready ? at + late : ready;
  clock.Show(shown);
  return shown;
}

}  // namespace

TEST(FrameClock, KeepsTheRateWithWaitsThatEndLate) {
  nanommo::FrameClock clock(60.0);
  double now = Frame(clock, 5.0, 0.006);
  const double began = now;
  for (int frame = 0; frame < 600; ++frame) {
    now = Frame(clock, now, 0.006, 0.001 * (1 + frame % 4));
  }
  EXPECT_NEAR(now, began + 600 * kPeriod, 0.005);
}

TEST(FrameClock, ShowsFramesEvenlyWhoseWorkVaries) {
  nanommo::FrameClock clock(60.0);
  double now = Frame(clock, 5.0, 0.006);
  for (int frame = 0; frame < 100; ++frame) {
    const double next = Frame(clock, now, 0.002 * (1 + frame * 5 % 8));
    EXPECT_NEAR(next - now, kPeriod, 1e-9) << frame;
    now = next;
  }
}

TEST(FrameClock, CatchesUpAfterAFrameThatWasTooLong) {
  nanommo::FrameClock clock(60.0);
  const double began = Frame(clock, 5.0, 0.006);
  double now = Frame(clock, began, 1.5 * kPeriod);
  now = Frame(clock, now, 0.002);
  EXPECT_NEAR(now, began + 2.0 * kPeriod, 1e-9);
}

TEST(FrameClock, StartsAgainAfterALongPause) {
  nanommo::FrameClock clock(60.0);
  double now = Frame(clock, 5.0, 2.0);
  EXPECT_DOUBLE_EQ(clock.now(), now);
  for (int frame = 0; frame < 3; ++frame) {
    const double next = Frame(clock, now, 0.002);
    EXPECT_NEAR(next - now, kPeriod, 1e-9);
    EXPECT_NEAR(clock.step(), kPeriod, 1e-9);
    now = next;
  }
}

TEST(FrameClock, StepsEvenlyThroughUnevenFrames) {
  nanommo::FrameClock clock(60.0);
  double now = Frame(clock, 5.0, 0.006);
  double least = 1.0;
  double most = 0.0;
  for (int frame = 0; frame < 400; ++frame) {
    now = Frame(clock, now, frame % 5 == 0 ? 2.0 * kPeriod : 1.02 * kPeriod);
    if (frame > 20) {
      least = std::min(least, clock.step());
      most = std::max(most, clock.step());
    }
  }
  EXPECT_LT(most - least, 0.15 * kPeriod);
  EXPECT_NEAR(clock.now(), now, kPeriod);
}

namespace {

// Seconds between the frames for the refreshes of a display.
std::vector<double> Taken(nanommo::RefreshPicker& picker, double display) {
  std::vector<double> gaps;
  double last = 0.0;
  for (int refresh = 1; refresh <= 720; ++refresh) {
    const double at = 5.0 + refresh / display;
    if (picker.Take(at)) {
      gaps.push_back(at - last);
      last = at;
    }
  }
  gaps.erase(gaps.begin(), gaps.begin() + 2);
  return gaps;
}

}  // namespace

TEST(RefreshPicker, TakesEvenRefreshesOfFasterDisplays) {
  for (const auto& [display, rate, each] :
       {std::tuple{60.0, 60.0, 1}, std::tuple{59.94, 60.0, 1},
        std::tuple{75.0, 60.0, 1}, std::tuple{120.0, 60.0, 2},
        std::tuple{144.0, 60.0, 2}, std::tuple{240.0, 60.0, 4},
        std::tuple{60.0, 30.0, 2}, std::tuple{120.0, 30.0, 4}}) {
    nanommo::RefreshPicker picker(rate);
    for (const double gap : Taken(picker, display)) {
      EXPECT_NEAR(gap, each / display, 1e-6) << display << " for " << rate;
    }
  }
}

TEST(RefreshPicker, TakesEachRefreshOfASlowerDisplay) {
  nanommo::RefreshPicker picker(60.0);
  for (const double gap : Taken(picker, 25.0)) {
    EXPECT_NEAR(gap, 1.0 / 25.0, 1e-6);
  }
}

TEST(RefreshPicker, GoesOnAfterAPauseAndWithAnotherRate) {
  nanommo::RefreshPicker picker(30.0);
  EXPECT_TRUE(picker.Take(5.0));
  EXPECT_FALSE(picker.Take(5.0 + 1.0 / 60.0));
  EXPECT_TRUE(picker.Take(9.0));
  EXPECT_FALSE(picker.Take(9.0 + 1.0 / 60.0));
  picker.set_rate(60.0);
  EXPECT_TRUE(picker.Take(9.0 + 2.0 / 60.0));
  EXPECT_TRUE(picker.Take(9.0 + 3.0 / 60.0));
}
