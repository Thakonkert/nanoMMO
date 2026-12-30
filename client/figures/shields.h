#ifndef NANOMMO_CLIENT_FIGURES_SHIELDS_H_
#define NANOMMO_CLIENT_FIGURES_SHIELDS_H_

#include <vector>

#include "client/render/triangles.h"
#include "common/content/items.pb.h"

namespace nanommo {

/// From y = 0 at its foot to y = `length` at its highest point, in meters, with
/// its front toward z and its rim at z = 0.
std::vector<Face> ForgeShield(const items::Shield& shield, float length);

}  // namespace nanommo

#endif  // NANOMMO_CLIENT_FIGURES_SHIELDS_H_
