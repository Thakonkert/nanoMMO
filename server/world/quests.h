#ifndef NANOMMO_SERVER_WORLD_QUESTS_H_
#define NANOMMO_SERVER_WORLD_QUESTS_H_

#include <cstdint>
#include <vector>

#include "absl/status/status.h"

#include "server/world/scene.h"
#include "server/world/townsfolk.h"

namespace nanommo {

/// The quests of the players, from an NPC that gives one to the prizes. A
/// Player has the progress.
class Quests {
 public:
  Quests(Scene& scene, const Townsfolk& townsfolk)
      : scene_(scene), townsfolk_(townsfolk) {}

  /// Gives the quests with `starts`, each once per character.
  void GiveStarting(uint32_t id, Player& player);

  absl::Status Take(uint32_t id, uint32_t npc, uint32_t quest);

  /// Counts the NPC as met. Fails for a person already met or of a later stage.
  absl::Status Hear(uint32_t id, uint32_t npc, uint32_t quest);

  /// Counts the places to visit that the player stands at. Once per step.
  void Arrive(uint32_t id, Player& player);

  absl::Status TurnIn(uint32_t id, uint32_t npc, uint32_t quest);

  /// NotFound if the player isn't on it.
  absl::Status GiveUp(uint32_t id, uint32_t quest);

  /// Forgets the quests, done or not, with the flags that they set, and gives
  /// those with `starts` again. The prizes stay.
  void StartOver(uint32_t id);

  /// Counts a kill for the quests that ask for it.
  void Count(uint32_t id, Player& player, const Monster& monster);

 private:
  /// Takes the quests that the player's flags rule out by `unless`, and returns
  /// them.
  std::vector<uint32_t> Close(Player& player) const;

  Scene& scene_;
  const Townsfolk& townsfolk_;
};

}  // namespace nanommo

#endif  // NANOMMO_SERVER_WORLD_QUESTS_H_
