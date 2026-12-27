#ifndef NANOMMO_COMMON_PROTOCOL_HARVESTS_H_
#define NANOMMO_COMMON_PROTOCOL_HARVESTS_H_

#include <cstdint>
#include <set>

#include "common/protocol/nanommo.pb.h"

namespace nanommo {

/// The harvested ResourceNodes of a client's land, from the World.harvests
/// messages.
class SeenHarvests {
 public:
  void Take(const protocol::Harvests& news);

  bool Gone(uint32_t node) const { return gone_.contains(node); }

  const std::set<uint32_t>& all() const { return gone_; }

  /// Incremented per message, and per message that starts the list over.
  uint32_t revision() const { return revision_; }
  uint32_t starts() const { return starts_; }

 private:
  std::set<uint32_t> gone_;
  uint32_t revision_ = 0;
  uint32_t starts_ = 0;
};

}  // namespace nanommo

#endif  // NANOMMO_COMMON_PROTOCOL_HARVESTS_H_
