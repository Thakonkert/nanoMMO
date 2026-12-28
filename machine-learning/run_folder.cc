#include "machine-learning/run_folder.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <exception>
#include <fstream>
#include <sstream>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include "machine-learning/walker.h"

namespace nanommo {

std::vector<Checkpoint> Checkpoints(const std::filesystem::path& folder) {
  std::vector<Checkpoint> found;
  std::error_code error;
  for (const auto& entry : std::filesystem::directory_iterator(folder, error)) {
    const std::string stem = entry.path().stem().string();
    if (entry.path().extension() != ".json" || !stem.ends_with('M')) continue;
    Checkpoint c{.path = entry.path()};
    const char* end = stem.data() + stem.size() - 1;
    const auto [at, bad] = std::from_chars(stem.data(), end, c.millions);
    if (bad == std::errc() && at == end) found.push_back(c);
  }
  std::ranges::sort(found, {}, &Checkpoint::millions);
  return found;
}

std::vector<Checkpoint> Spread(const std::vector<Checkpoint>& all, int count) {
  const int size = static_cast<int>(all.size());
  if (size <= count) return all;
  if (count < 2) return {all.back()};
  // The untrained policy, at 0, has no ratio to the others.
  const bool untrained = all.front().millions == 0;
  const double first = all[untrained ? 1 : 0].millions;
  const double ratio = all.back().millions / first;
  std::vector<Checkpoint> chosen;
  int next = 0;
  for (int i = 0; i < count; i++) {
    const double wanted =
        untrained && i == 0
            ? 0
            : first *
                  std::pow(ratio, (i - untrained) /
                                      std::max(count - 1.0 - untrained, 1.0));
    const int last = size - (count - i);
    while (next < last && std::abs(all[next + 1].millions - wanted) <=
                              std::abs(all[next].millions - wanted)) {
      next++;
    }
    if (i == count - 1) next = size - 1;
    chosen.push_back(all[next]);
    next++;
  }
  return chosen;
}

std::vector<Progress> ReadProgress(std::istream& csv) {
  std::vector<Progress> rows;
  std::string line;
  std::getline(csv, line);
  while (std::getline(csv, line)) {
    if (csv.eof()) break;
    std::istringstream fields(line);
    Progress row;
    char comma = 0;
    if (fields >> row.millions >> comma >> row.reward) {
      row.millions /= 1e6;
      rows.push_back(row);
    }
  }
  return rows;
}

std::vector<Progress> Averaged(const std::vector<Progress>& rows, int count) {
  const size_t size = rows.size();
  const size_t parts = std::min(size, static_cast<size_t>(count));
  std::vector<Progress> means;
  for (size_t i = 0; i < parts; i++) {
    const size_t from = i * size / parts;
    const size_t to = (i + 1) * size / parts;
    Progress mean;
    for (size_t k = from; k < to; k++) {
      mean.millions += rows[k].millions / (to - from);
      mean.reward += rows[k].reward / (to - from);
    }
    means.push_back(mean);
  }
  return means;
}

Walk MeasureWalk(const Policy& policy) {
  constexpr int kSkipped = 100;
  constexpr int kMeasured = 200;
  constexpr double kSeconds = kMeasured * CreatureBody::kControlStep;
  const Creature& creature = *policy.creature;
  CreatureWalker walker(policy);
  walker.Reset(0, 0, 0);
  PerLeg<bool> was(creature.legs.size());
  PerLeg<int> landed(creature.legs.size());
  Walk walk;
  for (int t = 0; t < kSkipped + kMeasured; t++) {
    walker.Step({.forward = creature.easy.forward});
    const PerLeg<bool> now = walker.body().FeetDown();
    if (t >= kSkipped) {
      walk.speed += walker.body().Sense().velocity[0] / kMeasured;
      for (size_t i = 0; i < now.size(); i++) landed[i] += now[i] && !was[i];
    }
    was = now;
  }
  walk.legs = static_cast<int>(
      std::ranges::count_if(landed, [](int n) { return n >= kSeconds; }));
  return walk;
}

RunFolder::RunFolder(std::filesystem::path folder)
    : folder_(std::move(folder)) {}

bool RunFolder::Read() {
  if (std::ifstream csv(folder_ / "training.csv"); csv) {
    progress_ = ReadProgress(csv);
  }
  for (const Checkpoint& c : Checkpoints(folder_)) {
    if (known_.contains(c.millions)) continue;
    try {
      Policy policy = LoadPolicy(c.path);
      const Walk walk = MeasureWalk(policy);
      known_.emplace(c.millions, Known{c, std::move(policy), walk});
      return true;
    } catch (const std::exception&) {
      continue;
    }
  }
  return false;
}

const Creature& RunFolder::creature() const {
  return known_.empty() ? Spider() : *known_.begin()->second.policy.creature;
}

std::vector<Checkpoint> RunFolder::Chosen(int count) const {
  std::vector<Checkpoint> all;
  all.reserve(known_.size());
  for (const auto& [millions, known] : known_) all.push_back(known.checkpoint);
  return Spread(all, count);
}

}  // namespace nanommo
