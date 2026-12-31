#ifndef NANOMMO_COMMON_CONTENT_LOOKS_H_
#define NANOMMO_COMMON_CONTENT_LOOKS_H_

#include <cstdint>

#include "common/content/figures.pb.h"
#include "common/content/looks.pb.h"
#include "common/content/rig.pb.h"

namespace nanommo {

/// Looks of a player who hasn't chosen them. Derived from the id, which gives
/// the same result on all clients.
protocol::Looks DerivedLooks(const figures::Figures& figures,
                             const rig::Rig& rig, uint32_t id);

protocol::Looks LooksOf(const figures::Preset& preset);

}  // namespace nanommo

#endif  // NANOMMO_COMMON_CONTENT_LOOKS_H_
