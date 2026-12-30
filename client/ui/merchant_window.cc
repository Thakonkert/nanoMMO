#include "client/ui/merchant_window.h"

#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <imgui.h>
#include "absl/strings/str_join.h"
#include "absl/strings/substitute.h"

#include "client/i18n/names.h"
#include "client/i18n/translations.h"
#include "client/ui/bag_window.h"
#include "client/ui/looks/pages.h"
#include "client/ui/shelf.h"
#include "client/ui/theme.h"
#include "server/world/inventory.h"

namespace nanommo {

namespace {

// Meters. The window closes beyond this distance.
constexpr float kLeave = 6.0f;

std::string GoldText(uint32_t gold) {
  return absl::Substitute(TrN("$0 gold", "$0 gold", gold), gold);
}

}  // namespace

void MerchantWindow::Open(uint32_t npc, std::string name,
                          std::vector<npcs::Ware> sells) {
  npc_ = npc;
  name_ = std::move(name);
  sells_ = std::move(sells);
}

std::optional<protocol::Buy> MerchantWindow::Build(
    const std::vector<Figure>& figures, const protocol::Inventory& bag) {
  if (!npc_) {
    return std::nullopt;
  }
  if (WalkedAway(figures, *npc_, kLeave)) {
    npc_.reset();
    return std::nullopt;
  }
  std::vector<std::pair<const npcs::Ware*, const items::Item*>> wares;
  for (const npcs::Ware& ware : sells_) {
    if (const auto item = items_.by_id.find(ware.item());
        item != items_.by_id.end()) {
      wares.emplace_back(&ware, &item->second);
    }
  }
  const auto count = static_cast<int>(wares.size());
  const ImVec2 display = ImGui::GetIO().DisplaySize;
  ImGui::SetNextWindowPos({display.x / 2, display.y * 0.46f},
                          ImGuiCond_Appearing, {0.5f, 0.5f});
  ImGui::SetNextWindowSize({ShelfWidth(count), 0.0f});
  bool open = true;
  BeginPanel(name_.c_str(), &open,
             ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings);
  SpokenText(Tr("Take your time, and tell me what you like."));
  ImGui::Separator();
  std::optional<protocol::Buy> buy;
  {
    Shelf shelf(count);
    for (const auto& [ware, item] : wares) {
      ImGui::PushID(static_cast<int>(ware->item()));
      items::Stack one;
      one.set_item(ware->item());
      shelf.Next();
      StackSlot(items_, &one, Shelf::picture());
      std::vector<std::string> facts = ItemLines(items_, one);
      facts.erase(facts.begin());
      shelf.Describe(NameOf(*item), absl::StrJoin(facts, ", "));
      const bool enough = bag.gold() >= ware->price();
      const bool fits = Inventory(bag).Add(items_, one) == 0;
      shelf.Price(GoldText(ware->price()), enough);
      if (shelf.Button("Buy", enough && fits)) {
        buy.emplace();
        buy->set_npc(*npc_);
        buy->set_item(ware->item());
      }
      if (!(enough && fits) &&
          ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
        Tooltip(enough ? Tr("Your bag is full. Make room for it first.")
                       : Tr("You haven't that much gold."));
      }
      ImGui::PopID();
    }
  }
  ImGui::Separator();
  looks::DrawCoin();
  ImGui::TextUnformatted(GoldText(bag.gold()).c_str());
  EndPanel();
  if (!open) {
    npc_.reset();
  }
  return buy;
}

}  // namespace nanommo
