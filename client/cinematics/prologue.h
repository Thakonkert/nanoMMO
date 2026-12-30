#ifndef NANOMMO_CLIENT_CINEMATICS_PROLOGUE_H_
#define NANOMMO_CLIENT_CINEMATICS_PROLOGUE_H_

#include "client/platform/args.h"
#include "client/ui/settings.h"
#include "common/content/cinematics.h"

namespace nanommo {

/// The shots before the first one with Player.you, which need no character.
///
/// ```
///   first start --> PrologueOf() --> login --> loading --> ArrivalOf() -->
///   game
/// ```
cinematics::Cinematic PrologueOf(cinematics::Cinematic cinematic);

/// The shots from the first one with Player.you on. None without such a shot.
cinematics::Cinematic ArrivalOf(cinematics::Cinematic cinematic);

/// Whether the prologue plays before the login. Not for a player who has logged
/// in before, nor where the login has no land behind it.
bool PrologueDue(const Args& args, const Settings& settings, bool crashed);

}  // namespace nanommo

#endif  // NANOMMO_CLIENT_CINEMATICS_PROLOGUE_H_
