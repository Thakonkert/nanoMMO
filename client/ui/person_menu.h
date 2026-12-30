#ifndef NANOMMO_CLIENT_UI_PERSON_MENU_H_
#define NANOMMO_CLIENT_UI_PERSON_MENU_H_

#include <optional>
#include <string>
#include <string_view>

#include "common/protocol/nanommo.pb.h"

namespace nanommo {

/// What a player can ask of another one, from a click on them in the world or
/// on their name in the chat.
///
/// ```
///  world click --> Open() --> Build() --> Ask()   --> Input to the server
///  chat name ----^                   \--> Begun() --> field of the chat
/// ```
class PersonMenu {
 public:
  enum class Action { kWhisper, kTrade, kDuel, kInvite, kGuild, kReport };

  /// Adds the request of an action to `input`. False for one that needs words
  /// from the player.
  static bool Ask(Action action, std::string_view name, protocol::Input& input);

  /// The start of a chat line for an action that needs words.
  static std::string Begun(Action action, std::string_view name);

  /// At the pointer. `under` is a line about them, or empty.
  void Open(std::string name, std::string under = "");

  const std::string& name() const { return name_; }

  /// `recruits` for a player who can ask others into their guild.
  std::optional<Action> Build(bool recruits);

 private:
  std::string name_;
  std::string under_;
  bool due_ = false;
};

}  // namespace nanommo

#endif  // NANOMMO_CLIENT_UI_PERSON_MENU_H_
