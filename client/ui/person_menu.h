#ifndef NANOMMO_CLIENT_UI_PERSON_MENU_H_
#define NANOMMO_CLIENT_UI_PERSON_MENU_H_

#include <optional>
#include <string>
#include <string_view>

#include "common/protocol/nanommo.pb.h"

namespace nanommo {

/// What a player can ask of another one, from a click on them in the world, on
/// their name in the chat or on their row in the friends list.
///
/// ```
///  world click ---> Open() --> Build() --> Ask()   --> Input to the server
///  chat name -----^                   \--> Begun() --> field of the chat
///  friends list --^
/// ```
class PersonMenu {
 public:
  enum class Action {
    kWhisper,
    kTrade,
    kDuel,
    kInvite,
    kGuild,
    kBefriend,
    kUnfriend,
    kReport
  };

  /// What the two are to each other, which picks the lines.
  struct Standing {
    /// Whether the player can ask others into their guild.
    bool recruits = false;
    bool listed = false;
    /// Known to be offline, which leaves what waits for them.
    bool away = false;
  };

  /// Adds the request of an action to `input`. False for one that needs words
  /// from the player.
  static bool Ask(Action action, std::string_view name, protocol::Input& input);

  /// The start of a chat line for an action that needs words.
  static std::string Begun(Action action, std::string_view name);

  /// At the pointer. `under` is a line about them, or empty.
  void Open(std::string name, std::string under = "");

  const std::string& name() const { return name_; }

  std::optional<Action> Build(const Standing& standing);

 private:
  std::string name_;
  std::string under_;
  bool due_ = false;
};

}  // namespace nanommo

#endif  // NANOMMO_CLIENT_UI_PERSON_MENU_H_
