#include "common/content/guilds.h"

#include <string_view>

#include "absl/status/status.h"

#include "common/content/text.h"

namespace nanommo {

absl::StatusOr<guilds::Guilds> ParseGuilds(std::string_view text) {
  guilds::Guilds rules;
  if (const absl::Status parsed = ParseText(text, rules); !parsed.ok()) {
    return parsed;
  }
  if (rules.founding_gold() == 0) {
    return absl::InvalidArgumentError("founding a guild must cost gold");
  }
  return rules;
}

}  // namespace nanommo
