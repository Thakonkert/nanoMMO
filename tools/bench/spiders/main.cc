// CPU time per frame for a number of spiders at 60 FPS.
//   nanommo_spiders_bench [spiders]

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <format>
#include <iostream>
#include <numbers>
#include <numeric>
#include <string_view>
#include <vector>

#include "absl/strings/numbers.h"

#include "client/figures/animator.h"
#include "client/figures/spiders.h"

namespace {

using Clock = std::chrono::steady_clock;

double MicrosecondsSince(Clock::time_point start) {
  return std::chrono::duration<double, std::micro>(Clock::now() - start)
      .count();
}

void Print(std::string_view what, std::vector<double> times, int spiders) {
  std::ranges::sort(times);
  const double mean = std::accumulate(times.begin(), times.end(), 0.0) /
                      static_cast<double>(times.size());
  const auto at = [&times](double share) {
    return times[static_cast<std::size_t>(share * (times.size() - 1))];
  };
  std::cout << std::format(
      "{:<8} mean {:8.2f} us   p50 {:8.2f} us   p99 {:8.2f} us   "
      "a spider {:.2f} us\n",
      what, mean, at(0.5), at(0.99), mean / spiders);
}

}  // namespace

int main(int argc, char** argv) {
  int count = 16;
  if ((argc > 1 && !absl::SimpleAtoi(argv[1], &count)) || count < 1) {
    std::cerr << "usage: nanommo_spiders_bench [spiders]\n";
    return 2;
  }
  nanommo::Spiders spiders;

  // Separate circles at the monsters' 1.8 m/s.
  std::vector<nanommo::Figure> figures(count);
  for (int i = 0; i < count; ++i) {
    figures[i].id = static_cast<uint32_t>(i + 1);
    figures[i].spider = true;
  }
  constexpr float kFrame = 1.0f / 60;
  constexpr int kWarmUp = 120;
  constexpr int kFrames = 60 * 30;
  std::vector<double> steps;
  std::vector<double> bodies;
  std::size_t parts = 0;
  for (int frame = -kWarmUp; frame < kFrames; ++frame) {
    const float t = static_cast<float>(frame + kWarmUp) * kFrame;
    for (int i = 0; i < count; ++i) {
      const float radius = 3.0f + 2.0f * static_cast<float>(i);
      const float angle = 1.8f * t / radius + static_cast<float>(i);
      figures[i].position = {radius * std::sin(angle), 0.0f,
                             radius * std::cos(angle)};
      figures[i].yaw = angle + std::numbers::pi_v<float> / 2;
    }
    const Clock::time_point start = Clock::now();
    spiders.Update(figures, kFrame);
    const double stepped = MicrosecondsSince(start);
    parts = 0;
    for (const nanommo::Figure& figure : figures) {
      parts += spiders.Parts(figure).size();
    }
    const double built = MicrosecondsSince(start) - stepped;
    if (frame < 0) continue;
    steps.push_back(stepped);
    bodies.push_back(built);
  }
  std::cout << std::format("{} spiders, {} parts to draw\n", count, parts);
  Print("steps", steps, count);
  Print("parts", bodies, count);
  return 0;
}
