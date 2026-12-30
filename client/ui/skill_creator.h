#ifndef NANOMMO_CLIENT_UI_SKILL_CREATOR_H_
#define NANOMMO_CLIENT_UI_SKILL_CREATOR_H_

#include <array>
#include <cstdint>
#include <optional>
#include <string>

#include "client/render/renderer.h"
#include "client/render/skill_preview.h"
#include "client/ui/game_menu.h"
#include "client/ui/hotbar.h"
#include "common/content/content.h"
#include "common/content/made.h"
#include "common/content/skills.h"
#include "common/protocol/nanommo.pb.h"

namespace nanommo {

/// Page of the Skills tab that joins moves into a skill.
///
/// ```
///  +-------------------------------+  name, damage, cooldown
///  |  the player tries the skill   |  the six moves
///  |  on a skeleton, SkillPreview  |  the element
///  +-------------------------------+  a name to type
///   Slash > Spin > Slam >  .  > .     Create   Back
/// ```
class SkillCreator {
 public:
  /// skills must outlive the creator, and may be read again in place.
  explicit SkillCreator(const SkillTable& skills) : skills_(&skills) {}

  void Open() { open_ = true; }
  bool open() const { return open_; }
  void Close() { open_ = false; }

  void Add(uint32_t beat);
  void TakeOut(int step);
  void set_element(uint32_t part);
  /// Id of the picked recipe, or 0 without a move.
  uint32_t picked() const { return MadeId(recipe_); }

  /// Whether the server would take the recipe, by its moves alone.
  bool Works() const;

  /// Renders the preview to a texture. Call it before the frame.
  void Render(const Renderer& renderer, const Content& content);

  std::optional<protocol::Design> BuildPage(const MenuPage& page, int level,
                                            const Hotbar& hotbar,
                                            const protocol::World& world);

 private:
  const Composed* Look() const;
  void DrawStage(const MenuPage& page) const;
  void BuildStrip(const MenuPage& page, const Composed* composed);
  /// Returns the lower end of what it draws, like the other parts below.
  float DrawFront(const MenuPage& page, const Hotbar& hotbar,
                  const Composed* composed) const;
  float BuildMoves(const MenuPage& page, int level);
  void BuildElements(int level);

  const SkillTable* skills_;
  bool open_ = false;
  MadeRecipe recipe_;
  /// Empty for the name of the composed skill.
  std::array<char, 21> name_{};
  /// Made when the page opens, in 20 ms, and again after a hot reload.
  std::optional<SkillPreview> preview_;
  const MadeSkills* previewed_ = nullptr;
};

}  // namespace nanommo

#endif  // NANOMMO_CLIENT_UI_SKILL_CREATOR_H_
