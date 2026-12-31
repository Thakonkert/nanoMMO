#ifndef NANOMMO_CLIENT_UI_FRIENDS_PAGE_H_
#define NANOMMO_CLIENT_UI_FRIENDS_PAGE_H_

#include <array>
#include <optional>
#include <string>
#include <vector>

#include "client/ui/game_menu.h"
#include "client/ui/players_near.h"
#include "common/protocol/nanommo.pb.h"

namespace nanommo {

/// Those who play first, each group by name.
std::vector<const protocol::Friend*> InOrder(const protocol::Friends& friends);

/// The land of a friend, or whether they play at all.
std::string WhereIs(const protocol::Friend& listed);

/// The Friends tab of the game menu.
class FriendsPage {
 public:
  /// Seconds between two looks at the list while the page is open. The server
  /// sends no news of friends on another instance.
  static constexpr double kLooks = 10.0;

  struct Choice {
    std::optional<protocol::FriendAction> action;
    /// The friend whose row was clicked, from the list passed in.
    const protocol::Friend* person = nullptr;
  };

  Choice Build(const MenuPage& page, const protocol::Friends& friends,
               const std::vector<PlayerNear>& near);

 private:
  /// Returns the friend that was clicked, or nullptr.
  static const protocol::Friend* BuildRows(const MenuPage& page,
                                           const protocol::Friends& friends);
  /// True as the page opens, and each kLooks after that.
  bool Looks();

  std::array<char, 17> name_{};
  PlayersNearList near_;
  int frame_ = -1;
  double looked_ = 0.0;
};

}  // namespace nanommo

#endif  // NANOMMO_CLIENT_UI_FRIENDS_PAGE_H_
