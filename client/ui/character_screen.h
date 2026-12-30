#ifndef NANOMMO_CLIENT_UI_CHARACTER_SCREEN_H_
#define NANOMMO_CLIENT_UI_CHARACTER_SCREEN_H_

#include <cstdint>
#include <map>
#include <optional>
#include <utility>
#include <vector>

#include "client/figures/animator.h"
#include "client/render/offscreen.h"
#include "client/render/renderer.h"
#include "client/ui/game_menu.h"
#include "common/content/factions.h"
#include "common/content/items.h"
#include "common/content/skills.h"
#include "common/protocol/nanommo.pb.h"

namespace nanommo {

/// Where the figure stands on the page, between its two columns, in pixels.
struct FigureFit {
  float middle = 0.0f;
  float foot = 0.0f;
  /// Of the picture, with some air over and under the figure.
  float tall = 0.0f;
  float wide = 0.0f;
};
FigureFit FitFigure(const MenuPage& page);

class CharacterScreen {
 public:
  CharacterScreen(const ItemTable& items,
                  const std::map<uint32_t, factions::Faction>& factions,
                  const SkillTable& skills)
      : items_(items), factions_(factions), skills_(skills) {}

  CharacterScreen(const CharacterScreen&) = delete;
  CharacterScreen& operator=(const CharacterScreen&) = delete;

  /// Renders the preview for BuildPage() to a texture. Call before the frame.
  void Render(const Renderer& renderer);

  std::optional<protocol::ItemAction> BuildPage(
      const MenuPage& page, const std::vector<Figure>& figures,
      const protocol::World& world, const protocol::Inventory& bag);

 private:
  const ItemTable& items_;
  const std::map<uint32_t, factions::Faction>& factions_;
  const SkillTable& skills_;
  void DrawNumbers(const MenuPage& page, const Figure& you,
                   const protocol::World& world,
                   const protocol::Inventory& bag) const;
  void DrawWorth(const MenuPage& page, const Figure& you,
                 const protocol::Inventory& bag) const;
  std::optional<protocol::ItemAction> BuildGear(
      const MenuPage& page, const protocol::Inventory& bag) const;

  /// Draws the figure, which a drag turns.
  void BuildFigure(const MenuPage& page, const Texture2D& figure);

  std::optional<Offscreen> preview_;
  /// Radians.
  float turn_ = 0.0f;
};

}  // namespace nanommo

#endif  // NANOMMO_CLIENT_UI_CHARACTER_SCREEN_H_
