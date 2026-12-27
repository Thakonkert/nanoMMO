#ifndef NANOMMO_SERVER_WORLD_HARVESTED_H_
#define NANOMMO_SERVER_WORLD_HARVESTED_H_

#include <chrono>
#include <cstdint>
#include <map>
#include <vector>

namespace nanommo {

/// A ResourceNode that was harvested, or that grew back.
struct HarvestChange {
  uint32_t node = 0;
  bool gone = false;
};

/// The ResourceNodes of a land that were harvested, until they grow back. They
/// aren't saved, so all are back after a restart.
class Harvested {
 public:
  /// `back` is a time of Scene::clock().
  void Take(uint32_t node, std::chrono::nanoseconds back);

  bool Has(uint32_t node) const { return back_.contains(node); }

  void Step(std::chrono::nanoseconds clock);

  /// When each is back, by node.
  const std::map<uint32_t, std::chrono::nanoseconds>& all() const {
    return back_;
  }

  /// The last change of each node since the last call.
  std::vector<HarvestChange> TakeChanges();

 private:
  std::map<uint32_t, std::chrono::nanoseconds> back_;
  std::map<uint32_t, bool> changes_;
};

}  // namespace nanommo

#endif  // NANOMMO_SERVER_WORLD_HARVESTED_H_
