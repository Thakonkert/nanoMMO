#include "client/ui/credits.h"

#include <array>
#include <span>

namespace nanommo {

std::span<const char* const> Contributors() {
  static constexpr std::array<const char*, 8> kPeople = {
      "ak5352",     "anshii360", "bugzee567", "henilShah110",
      "nenuadrian", "praya-sh",  "umarcodes", "zzylos"};
  return kPeople;
}

}  // namespace nanommo
