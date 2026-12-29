#include "client/ui/credits.h"

#include <array>
#include <span>

namespace nanommo {

std::span<const char* const> Contributors() {
  static constexpr std::array<const char*, 3> kPeople = {
      "ak5352", "henilShah110", "nenuadrian"};
  return kPeople;
}

}  // namespace nanommo
