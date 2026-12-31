#include "client/scenery/firework_shows.h"

#include <chrono>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <string>
#include <utility>
#include <vector>

#include "common/terrain/noise.h"

namespace nanommo {

namespace {

// Of Darkness(), from which on a show goes on.
constexpr float kDarkEnough = 0.6f;

// Seconds.
constexpr double kLongestStep = 1.0;

constexpr float kSmallest = 0.8f;
constexpr float kBiggest = 1.15f;

// From 0 to 1, by the shell and what it is for.
float Chance(uint32_t seed, int32_t use) {
  return static_cast<float>(Hash(seed, use, 0) >> 8) / 16777215.0f;
}

float Between(float a, float b, float share) { return a + (b - a) * share; }

ShowShell ShellOf(const fireworks::Show& show, std::string kind, double launch,
                  uint32_t seed) {
  const float angle = 2.0f * std::numbers::pi_v<float> * Chance(seed, 1);
  const float away = Between(show.inner(), show.outer(), Chance(seed, 2));
  return {.kind = std::move(kind),
          .launch = launch,
          .at = {.x = show.x() + away * std::sin(angle),
                 .z = show.z() + away * std::cos(angle)},
          .over = Between(show.low(), show.high(), Chance(seed, 3)),
          .size = Between(kSmallest, kBiggest, Chance(seed, 4)),
          .seed = seed};
}

}  // namespace

bool InSeason(const fireworks::Show& show, double now) {
  if (show.first() == 0) {
    return true;
  }
  const std::chrono::sys_seconds seconds{
      std::chrono::seconds(static_cast<int64_t>(std::floor(now)))};
  const std::chrono::year_month_day date{
      std::chrono::floor<std::chrono::days>(seconds)};
  const uint32_t today = 100 * static_cast<unsigned>(date.month()) +
                         static_cast<unsigned>(date.day());
  return show.first() <= show.last()
             ? today >= show.first() && today <= show.last()
             : today >= show.first() || today <= show.last();
}

std::vector<ShowShell> ShellsOf(const fireworks::Show& show, double from,
                                double to) {
  std::vector<ShowShell> shells;
  const double every = show.every();
  const double apart = show.apart();
  const auto volleys = static_cast<int64_t>(show.lasts() / show.apart());
  for (auto night = static_cast<int64_t>(std::floor(from / every));
       static_cast<double>(night) * every < to; ++night) {
    const double starts = static_cast<double>(night) * every;
    for (int64_t volley = 0; volley < volleys; ++volley) {
      const double launch = starts + static_cast<double>(volley) * apart;
      if (launch < from || launch >= to) {
        continue;
      }
      const bool last = volley + 1 == volleys && show.finale_size() > 0;
      const int count =
          last ? show.finale_size() : static_cast<int>(show.volley());
      for (int i = 0; i < count; ++i) {
        const uint32_t seed =
            Hash(static_cast<uint32_t>(night), static_cast<int32_t>(volley), i);
        const auto pick = static_cast<int>(
            Hash(seed, 0, 0) % static_cast<uint32_t>(show.kinds_size()));
        ShowShell shell = ShellOf(
            show, last ? show.finale(i) : show.kinds(pick), launch, seed);
        if (last && i == 0) {
          shell.at = {.x = show.x(), .z = show.z()};
          shell.over = show.high();
          shell.size = kBiggest;
        }
        shells.push_back(std::move(shell));
      }
    }
  }
  return shells;
}

void FireworkShows::Update(double from, double to, const Sky& sky, Vector3 eye,
                           Fireworks& fireworks) const {
  if (to <= from || to - from > kLongestStep) {
    return;
  }
  for (const fireworks::Show& show : shows_) {
    if (show.land() != sky.land || !InSeason(show, to) ||
        (!show.by_day() && sky.darkness < kDarkEnough)) {
      continue;
    }
    for (const ShowShell& shell : ShellsOf(show, from, to)) {
      const Place at = sky.terrain.InWorld(shell.at);
      const float ground = sky.terrain.Height(at.x, at.z);
      fireworks.Launch({.kind = shell.kind,
                        .from = {at.x, ground, at.z},
                        .burst = {at.x, ground + shell.over, at.z},
                        .size = shell.size,
                        .yaw = std::atan2(eye.x - at.x, eye.z - at.z),
                        .seed = shell.seed,
                        .age = static_cast<float>(to - shell.launch)});
    }
  }
}

}  // namespace nanommo
