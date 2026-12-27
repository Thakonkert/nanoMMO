#include "common/protocol/harvests.h"

#include <cstdint>

namespace nanommo {

void SeenHarvests::Take(const protocol::Harvests& news) {
  if (news.fresh()) {
    gone_.clear();
    ++starts_;
  }
  gone_.insert(news.gone().begin(), news.gone().end());
  for (const uint32_t node : news.back()) {
    gone_.erase(node);
  }
  ++revision_;
}

}  // namespace nanommo
