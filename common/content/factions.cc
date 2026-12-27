#include "common/content/factions.h"

#include <cstdint>
#include <map>
#include <set>
#include <string_view>
#include <vector>

#include "absl/strings/str_cat.h"

#include "common/content/checks.h"
#include "common/content/text.h"

namespace nanommo {

absl::StatusOr<std::map<uint32_t, factions::Faction>> ParseFactions(
    std::string_view text) {
  factions::Factions file;
  const absl::Status parsed = ParseText(text, file);
  if (!parsed.ok()) {
    return parsed;
  }
  absl::StatusOr<std::map<uint32_t, factions::Faction>> by_id =
      ById(file.factions());
  if (!by_id.ok()) {
    return by_id.status();
  }
  // A herald belongs to one faction.
  std::set<uint32_t> heralds;
  for (const auto& [id, faction] : *by_id) {
    if (faction.color() == 0) {
      return absl::InvalidArgumentError(
          absl::StrCat(faction.name(), " has no colour"));
    }
    if (faction.herald() == 0) {
      return absl::InvalidArgumentError(
          absl::StrCat(faction.name(), " has no herald"));
    }
    if (!heralds.insert(faction.herald()).second) {
      return absl::InvalidArgumentError(
          absl::StrCat("two factions have the herald ", faction.herald()));
    }
  }
  return by_id;
}

const factions::Faction* HeraldOf(
    const std::map<uint32_t, factions::Faction>& factions, uint32_t kind) {
  for (const auto& [id, faction] : factions) {
    if (faction.herald() == kind) {
      return &faction;
    }
  }
  return nullptr;
}

bool IsClothing(items::Slot slot) {
  switch (slot) {
    case items::SLOT_HEAD:
    case items::SLOT_BODY:
    case items::SLOT_LEGS:
    case items::SLOT_FEET:
    case items::SLOT_BACK:
      return true;
    default:
      return false;
  }
}

std::vector<uint32_t> InUniform(const factions::Faction& faction,
                                const ItemTable& items,
                                std::vector<uint32_t> wearing) {
  if (faction.uniform().empty()) {
    return wearing;
  }
  std::erase_if(wearing, [&items](uint32_t id) {
    const auto item = items.by_id.find(id);
    return item != items.by_id.end() && IsClothing(item->second.equip().slot());
  });
  wearing.insert(wearing.end(), faction.uniform().begin(),
                 faction.uniform().end());
  return wearing;
}

}  // namespace nanommo
