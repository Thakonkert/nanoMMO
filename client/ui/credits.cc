#include "client/ui/credits.h"

#include <array>
#include <span>

namespace nanommo {

std::span<const char* const> Contributors() {
  static constexpr std::array<const char*, 5> kPeople = {
      "ak5352", "henilShah110", "nenuadrian", "praya-sh", "zzylos"};
  return kPeople;
}

}  // namespace nanommo
