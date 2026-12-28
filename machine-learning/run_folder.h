#ifndef NANOMMO_MACHINE_LEARNING_RUN_FOLDER_H_
#define NANOMMO_MACHINE_LEARNING_RUN_FOLDER_H_

#include <filesystem>  // NOLINT(build/c++17)
#include <istream>
#include <map>
#include <vector>

#include "machine-learning/policy.h"

namespace nanommo {

/// A policy that nanommo_rl_train wrote during a run, such as 02M.json.
struct Checkpoint {
  int millions = 0;
  std::filesystem::path path;

  bool operator==(const Checkpoint&) const = default;
};

/// In the order of their steps.
std::vector<Checkpoint> Checkpoints(const std::filesystem::path& folder);

/// At most `count`, with the first and the last, and the others spaced by
/// ratio, since a policy changes most early in a run.
std::vector<Checkpoint> Spread(const std::vector<Checkpoint>& all, int count);

struct Progress {
  double millions = 0;
  double reward = 0;
};

/// Rows of training.csv. Skips a last line that is still being written.
std::vector<Progress> ReadProgress(std::istream& csv);

/// Averages neighbors into at most `count` rows, for a curve without noise.
std::vector<Progress> Averaged(const std::vector<Progress>& rows, int count);

struct Walk {
  /// Mean over the ground along the heading, m/s.
  double speed = 0;
  /// Legs that land at least once a second.
  int legs = 0;
};

/// Walks ahead at the easy speed of the creature for 6 s and measures the last
/// 4. Takes about 30 ms.
Walk MeasureWalk(const Policy& policy);

/// The folder that nanommo_rl_train writes to, read again as it grows.
class RunFolder {
 public:
  struct Known {
    Checkpoint checkpoint;
    Policy policy;
    Walk walk;
  };

  explicit RunFolder(std::filesystem::path folder);

  /// Loads at most one new checkpoint, to keep a frame short, and returns
  /// whether it did. A file that is still being written is left for later.
  bool Read();

  /// By their millions of steps.
  const std::map<int, Known>& known() const { return known_; }
  const std::vector<Progress>& progress() const { return progress_; }
  /// The spider until the first checkpoint is known.
  const Creature& creature() const;
  std::vector<Checkpoint> Chosen(int count) const;

 private:
  std::filesystem::path folder_;
  std::map<int, Known> known_;
  std::vector<Progress> progress_;
};

}  // namespace nanommo

#endif  // NANOMMO_MACHINE_LEARNING_RUN_FOLDER_H_
