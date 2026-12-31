#ifndef NANOMMO_CLIENT_UI_PARTY_WINDOW_H_
#define NANOMMO_CLIENT_UI_PARTY_WINDOW_H_

#include <array>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include <imgui.h>
#include <raylib.h>

#include "client/figures/animator.h"
#include "client/ui/game_menu.h"
#include "client/ui/looks/fight.h"
#include "client/ui/players_near.h"
#include "common/content/items.h"
#include "common/protocol/nanommo.pb.h"

namespace nanommo {

class PartyWindow {
 public:
  /// At most, and fewer where less room is left.
  static constexpr std::size_t kShown = 10;

  /// Seconds to hide the invitation after an answer, like in a duel.
  static constexpr double kAnswering = 1.0;

  /// rows draws the list, which ends above foot and scrolls, and hoods the
  /// compact portraits of a phone.
  std::optional<protocol::PartyAction> Build(const protocol::Party& party,
                                             uint32_t you, Vector2 corner,
                                             float foot, bool rows,
                                             bool hoods = true);

  std::optional<protocol::PartyAction> BuildPage(
      const MenuPage& page, const protocol::Party& party, uint32_t you,
      const std::vector<PlayerNear>& near);

  void Follow(const protocol::Party& party, const std::vector<Figure>& figures,
              const ItemTable& items);

 private:
  std::optional<protocol::PartyAction> BuildQuestion(const std::string& from);
  /// What a player without a party reads, from y on. Returns the lower edge.
  static float BuildAlone(const MenuPage& page, float y);
  /// How many members fit under each other.
  static int RowsIn(const MenuPage& page);
  /// Returns the lower edge.
  static float BuildMembers(const MenuPage& page, const protocol::Party& party);
  void DrawHoods(const std::vector<const protocol::PartyMember*>& others,
                 Vector2 corner) const;
  looks::MemberFace FaceOf(const protocol::PartyMember& member,
                           bool leader) const;

  /// Where the layout has the list, which follows it until the player drags it.
  Vector2 home_{};
  bool moved_ = false;
  std::map<uint32_t, ImU32> cloths_;
  std::array<char, 17> asked_{};
  PlayersNearList near_;
  std::string asked_by_;
  double answered_ = -kAnswering;
};

}  // namespace nanommo

#endif  // NANOMMO_CLIENT_UI_PARTY_WINDOW_H_
