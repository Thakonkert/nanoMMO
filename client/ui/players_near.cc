#include "client/ui/players_near.h"

#include <algorithm>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <imgui.h>
#include <raymath.h>
#include "absl/strings/substitute.h"

#include "client/i18n/translations.h"
#include "client/ui/looks/dark.h"
#include "client/ui/theme.h"

namespace nanommo {

namespace {

// Points between the two halves of a page.
constexpr float kApart = 72.0f;

}  // namespace

std::vector<PlayerNear> PlayersNear(const std::vector<Figure>& figures,
                                    bool battle) {
  std::vector<PlayerNear> players;
  const auto you = std::ranges::find_if(figures, &Figure::you);
  if (you == figures.end()) {
    return players;
  }
  for (const Figure& figure : figures) {
    if (figure.you || figure.monster || figure.npc || figure.name.empty() ||
        (battle && figure.faction != you->faction)) {
      continue;
    }
    players.push_back(
        {.name = figure.name,
         .guild = figure.guild,
         .level = figure.level,
         .away = Vector3Distance(figure.position, you->position)});
  }
  std::ranges::sort(players, {}, &PlayerNear::away);
  return players;
}

std::vector<PlayerNear> LeaveOut(std::vector<PlayerNear> players,
                                 const std::vector<std::string_view>& names) {
  std::erase_if(players, [&](const PlayerNear& player) {
    return std::ranges::find(names, player.name) != names.end();
  });
  return players;
}

std::optional<MenuPage> SplitForPlayersNear(MenuPage& page) {
  if (page.small) {
    return std::nullopt;
  }
  MenuPage right = page;
  const float half = (page.wide() - Ui(kApart)) / 2.0f;
  right.min.x = page.max.x - half;
  page.max.x = page.min.x + half;
  return right;
}

std::optional<std::string> PlayersNearList::Build(
    const MenuPage& page, const std::vector<PlayerNear>& players,
    const char* ask, const char* asked) {
  const Fonts& fonts = GetFonts();
  ImDrawList* draw = ImGui::GetWindowDrawList();
  const float row = Ui(38.0f);
  ImVec2 at = page.min;
  at.y += looks::Say(draw, fonts.bold, Ui(21.0f), at, looks::kChalk,
                     Tr("Players nearby")) +
          Ui(8.0f);
  if (players.empty()) {
    looks::Say(draw, fonts.text, Ui(18.0f), at, looks::kAsh,
               Tr("There's nobody around right now. A town is a good place to "
                  "meet others."),
               page.wide());
    return std::nullopt;
  }
  std::optional<std::string> clicked;
  ImGui::SetCursorScreenPos(at);
  ImGui::BeginChild("##near", {page.wide(), std::max(page.max.y - at.y, row)},
                    ImGuiChildFlags_NavFlattened, ImGuiWindowFlags_NoScrollbar);
  draw = ImGui::GetWindowDrawList();
  at = ImGui::GetCursorScreenPos();
  const float wide = page.wide() - Ui(16.0f);
  for (const PlayerNear& player : InRows(players)) {
    const bool waits = Asked(player.name);
    ImGui::PushID(player.name.c_str());
    ImGui::BeginDisabled(waits);
    const looks::PageRow touched = looks::Row("##row", at, {wide, row}, false);
    ImGui::EndDisabled();
    ImGui::PopID();
    if (touched.hovered) {
      draw->AddRectFilled(at, {at.x + wide, at.y + row},
                          Faded(looks::kChalk, 0.07f));
    }
    if (touched.clicked) {
      clicked = player.name;
      asked_at_[player.name] = ImGui::GetTime();
    }
    looks::Say(draw, fonts.bold, Ui(19.0f), {at.x + Ui(6.0f), at.y + Ui(6.0f)},
               looks::kChalk, player.name);
    looks::Say(draw, fonts.text, Ui(17.0f),
               {at.x + wide * 0.42f, at.y + Ui(7.0f)}, looks::kAsh,
               absl::Substitute(Tr("Level $0"), player.level));
    looks::SayRight(draw, waits ? fonts.text : fonts.bold, Ui(17.0f),
                    {at.x + wide - Ui(6.0f), at.y + Ui(7.0f)},
                    waits             ? looks::kDust
                    : touched.hovered ? looks::kChalk
                                      : looks::kAsh,
                    Tr(waits ? asked : ask));
    at.y += row;
    looks::Hairline(draw, {at.x, at.y - Ui(1.0f)},
                    {at.x + wide, at.y - Ui(1.0f)},
                    Faded(looks::kChalk, 0.14f));
  }
  ImGui::SetCursorScreenPos(at);
  ImGui::Dummy({1.0f, 1.0f});
  looks::ShowMore();
  ImGui::EndChild();
  return clicked;
}

std::vector<PlayerNear> PlayersNearList::InRows(
    const std::vector<PlayerNear>& players) {
  const int frame = ImGui::GetFrameCount();
  if (std::exchange(frame_, frame) < frame - 1) {
    rows_.clear();
  }
  std::erase_if(rows_, [&](const std::string& name) {
    return std::ranges::find(players, name, &PlayerNear::name) == players.end();
  });
  for (const PlayerNear& player : players) {
    if (std::ranges::find(rows_, player.name) == rows_.end()) {
      rows_.push_back(player.name);
    }
  }
  std::vector<PlayerNear> ordered;
  ordered.reserve(rows_.size());
  for (const std::string& name : rows_) {
    ordered.push_back(*std::ranges::find(players, name, &PlayerNear::name));
  }
  return ordered;
}

bool PlayersNearList::Asked(const std::string& name) const {
  const auto at = asked_at_.find(name);
  return at != asked_at_.end() && ImGui::GetTime() - at->second < kAsked;
}

}  // namespace nanommo
