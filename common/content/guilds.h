#ifndef NANOMMO_COMMON_CONTENT_GUILDS_H_
#define NANOMMO_COMMON_CONTENT_GUILDS_H_

#include <string_view>

#include "absl/status/statusor.h"

#include "common/content/guilds.pb.h"

namespace nanommo {

/// The guild rules of the world, such as the price to found one.
absl::StatusOr<guilds::Guilds> ParseGuilds(std::string_view text);

}  // namespace nanommo

#endif  // NANOMMO_COMMON_CONTENT_GUILDS_H_
