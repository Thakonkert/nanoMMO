#ifndef NANOMMO_COMMON_CONTENT_CONTENT_H_
#define NANOMMO_COMMON_CONTENT_CONTENT_H_

#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <string_view>

#include "absl/status/statusor.h"

#include "common/content/automatons.h"
#include "common/content/campus.h"
#include "common/content/cinematics.h"
#include "common/content/combat.h"
#include "common/content/corruption.h"
#include "common/content/factions.h"
#include "common/content/figures.h"
#include "common/content/fireworks.h"
#include "common/content/guilds.h"
#include "common/content/items.h"
#include "common/content/monsters.h"
#include "common/content/npcs.h"
#include "common/content/quests.h"
#include "common/content/recipes.h"
#include "common/content/resources.h"
#include "common/content/rig.h"
#include "common/content/skills.h"
#include "common/content/world.h"

namespace nanommo {

/// The game's content, as read by the servers and the clients.
///
/// ```
///   data/*.txtpb
///     |
///     | ReadContent() parses each file, CheckContent() checks references
///     v
///   Content -------- PackContent(), in nanommo_pack -----> content.pack
///     |           |                                             |
///     | world     | development                                 | ReadPack()
///     | server    | client                                      v
///     |           |                                       release client
///     v           v                                             v
///   ClientHash()  ClientHash()                            ClientHash()
///     |           |                                             |
///     |           +----------------------+----------------------+
///     | Consul, login server             v
///     +----- WorldListing.content ---> LoginScreen, which locks a mismatch
/// ```
struct Content {
  automatons::Automatons automatons;
  campus::Campus campus;
  CinematicTable cinematics;
  combat::Combat combat;
  corruption::Corruption corruption;
  std::map<uint32_t, skills::Emote> emotes;
  std::map<uint32_t, factions::Faction> factions;
  figures::Figures figures;
  fireworks::Fireworks fireworks;
  guilds::Guilds guilds;
  ItemTable items;
  MonsterTable monsters;
  NpcTable npcs;
  std::map<uint32_t, quests::Quest> quests;
  std::map<uint32_t, recipes::Recipe> recipes;
  ResourceTable resources;
  rig::Rig rig;
  SkillTable skills;
  world::World world;
};

absl::StatusOr<Content> ReadContent(const std::string& folder);

/// Checks references between files, such as the items of a recipe.
absl::Status CheckContent(const Content& content);

/// The kinds of monsters that a land starts with, by their ids. Those that
/// others summon aren't among them.
std::set<uint32_t> MonstersOf(const Content& content, std::string_view land);

/// The kinds of NPCs that stand in a land, by their ids.
std::set<uint32_t> NpcsOf(const Content& content, std::string_view land);

/// Whether an NPC looks like an animal, with a body that has another rig than
/// the players'.
bool IsAnimal(const npcs::Look& look, const MonsterTable& monsters);

/// FNV-1a hash of the fields that the client and the server have to agree on.
uint64_t ClientHash(const Content& content);

}  // namespace nanommo

#endif  // NANOMMO_COMMON_CONTENT_CONTENT_H_
