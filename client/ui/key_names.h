#ifndef NANOMMO_CLIENT_UI_KEY_NAMES_H_
#define NANOMMO_CLIENT_UI_KEY_NAMES_H_

#include <span>
#include <string>

#include "client/platform/key_table.h"

namespace nanommo {

/// What is printed on a key of the player's keyboard, such as "R" or "Space".
std::string KeyName(int key);
/// Of the key that has the action in KeysInUse(), or of the button while a
/// gamepad is in use and has one for it.
std::string KeyName(Action action);

/// The translation of a text, with $0, $1 and so on as the keys of the actions.
std::string Keyed(const char* text, std::span<const Action> actions);

}  // namespace nanommo

#endif  // NANOMMO_CLIENT_UI_KEY_NAMES_H_
