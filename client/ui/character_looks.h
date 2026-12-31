#ifndef NANOMMO_CLIENT_UI_CHARACTER_LOOKS_H_
#define NANOMMO_CLIENT_UI_CHARACTER_LOOKS_H_

#include <raylib.h>

#include "common/content/figures.pb.h"
#include "common/content/rig.pb.h"
#include "common/protocol/nanommo.pb.h"

namespace nanommo {

/// The presets and a row for each part of a character's looks, in the form of
/// the login. Writes what the player picks into `looks`.
void LooksRows(const figures::Figures& figures, const rig::Rig& rig,
               Color cloth, protocol::Looks* looks);

/// One of the presets at random, or AnyLooks() without presets.
protocol::Looks FirstLooks(const figures::Figures& figures,
                           const rig::Rig& rig);

/// Each part at random.
protocol::Looks AnyLooks(const figures::Figures& figures, const rig::Rig& rig);

}  // namespace nanommo

#endif  // NANOMMO_CLIENT_UI_CHARACTER_LOOKS_H_
