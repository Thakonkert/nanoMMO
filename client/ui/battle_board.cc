#include "client/ui/battle_board.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include <imgui.h>
#include <imgui_internal.h>
#include <raylib.h>
#include "absl/strings/str_cat.h"
#include "absl/strings/str_format.h"
#include "absl/strings/substitute.h"
#include "extras/IconsFontAwesome6.h"

#include "client/i18n/names.h"
#include "client/i18n/translations.h"
#include "client/ui/guild_window.h"
#include "client/ui/looks/carve.h"
#include "client/ui/looks/dark.h"
#include "client/ui/looks/grounds.h"
#include "client/ui/looks/hand.h"
#include "client/ui/looks/plates.h"
#include "client/ui/theme.h"
#include "common/terrain/lands.h"

namespace nanommo {

namespace {

constexpr float kFactionWidth = 162.0f;

// Points of the title of a guild war and of a dungeon.
constexpr float kTitle = 38.0f;

uint32_t CountOf(const google::protobuf::Map<uint32_t, uint32_t>& counts,
                 uint32_t faction) {
  const auto found = counts.find(faction);
  return found != counts.end() ? found->second : 0;
}

// Text or an icon with the middle of its ink at `middle`. Returns the right
// end.
float WriteOnLine(ImDrawList* draw, ImFont* font, float size, float left,
                  float middle, ImU32 color, const std::string& text) {
  unsigned int first = 0;
  ImTextCharFromUtf8(&first, text.c_str(), nullptr);
  const ImFontGlyph* glyph =
      font->GetFontBaked(size)->FindGlyph(static_cast<ImWchar>(first));
  looks::Write(draw, font, size,
               {left, middle - (glyph->Y0 + glyph->Y1) / 2.0f}, color, text);
  return left + looks::Extent(font, size, text).x;
}

// Kills and towers, on either side of a bar.
class Tally {
 public:
  explicit Tally(const Rank& rank)
      : kills_(absl::StrCat(rank.kills)), towers_(absl::StrCat(rank.towers)) {}

  float Width() const {
    ImFont* font = GetFonts().text;
    float width = 2.0f * (Ui(kToIcon) + Ui(kToBar)) + Ui(kBar);
    for (const std::string& piece :
         {kills_, std::string(ICON_FA_SKULL), towers_,
          std::string(ICON_FA_CHESS_ROOK)}) {
      width += looks::Extent(font, Ui(kSize), piece).x;
    }
    return width;
  }

  void Draw(ImDrawList* draw, float left, float middle) const {
    ImFont* font = GetFonts().text;
    const auto count = [&](const std::string& number, const char* icon) {
      left = WriteOnLine(draw, font, Ui(kSize), left, middle, looks::kBone,
                         number);
      left = WriteOnLine(draw, font, Ui(kSize), left + Ui(kToIcon), middle,
                         looks::kWaiting, icon);
    };
    count(kills_, ICON_FA_SKULL);
    left += Ui(kToBar);
    draw->AddRectFilled({left, middle - Ui(kBarHalf)},
                        {left + Ui(kBar), middle + Ui(kBarHalf)},
                        looks::kWaiting);
    left += Ui(kBar) + Ui(kToBar);
    count(towers_, ICON_FA_CHESS_ROOK);
  }

 private:
  static constexpr float kSize = 15.0f;
  static constexpr float kToIcon = 4.0f;
  static constexpr float kToBar = 7.0f;
  static constexpr float kBar = 1.5f;
  static constexpr float kBarHalf = 9.0f;

  std::string kills_;
  std::string towers_;
};

// In the middle of a column between left and right.
void DrawFaction(ImDrawList* draw, float left, float right, float top,
                 const Rank& rank, const factions::Faction& faction,
                 bool lobby) {
  constexpr float kPennant = 0.86f;
  const Fonts& fonts = GetFonts();
  const std::string large = absl::StrCat(lobby ? rank.waiting : rank.score);
  const float size = Ui(large.size() > 3 ? 28.0f : 34.0f);
  const std::string name = NameOf(faction);
  const Tally tally(rank);
  const float cloth = Ui(looks::kPennantWide) * kPennant;
  const float gap = Ui(9.0f);
  const ImVec2 count = looks::Extent(fonts.title, size, large);
  const float named = looks::Extent(fonts.bold, Ui(17.0f), name).x;
  const float text = lobby ? named : std::max(named, tally.Width());
  const float width = cloth + count.x + text + 2.0f * gap;
  float at = std::max(left, (left + right - width) / 2.0f);
  looks::DrawPennant(draw, {at + cloth / 2.0f, top + Ui(38.0f)}, faction,
                     kPennant);
  at += cloth + gap;
  WriteOnLine(draw, fonts.title, size, at, top + Ui(20.0f), looks::kBone,
              large);
  const float middle = at + count.x + gap + text / 2.0f;
  looks::Write(draw, fonts.bold, Ui(17.0f),
               {middle - named / 2.0f, top + Ui(lobby ? 10.0f : 0.0f)},
               looks::kBone, name);
  if (!lobby) {
    tally.Draw(draw, middle - tally.Width() / 2.0f, top + Ui(31.0f));
  }
}

struct Line {
  ImFont* font = nullptr;
  float size = 0.0f;
  ImU32 color = 0;
  std::string text;
};

// A line for each that `text` breaks into at `widest`.
void Wrap(const Line& text, float widest, std::vector<Line>& lines) {
  const char* at = text.text.c_str();
  const char* end = at + text.text.size();
  while (at < end) {
    const char* stop =
        text.font->CalcWordWrapPosition(text.size, at, end, widest);
    stop = stop == at ? end : stop;
    lines.push_back({.font = text.font,
                     .size = text.size,
                     .color = text.color,
                     .text = std::string(at, stop)});
    at = stop;
    while (at < end && *at == ' ') {
      ++at;
    }
  }
}

}  // namespace

std::string HoursLeft(uint32_t seconds) {
  return absl::StrFormat("%02d:%02d:%02d", seconds / 3600, seconds / 60 % 60,
                         seconds % 60);
}

std::vector<Rank> Ranked(
    const protocol::Battle& battle,
    const std::map<uint32_t, factions::Faction>& factions) {
  std::vector<Rank> ranked;
  ranked.reserve(factions.size());
  for (const auto& [id, faction] : factions) {
    ranked.push_back({.faction = id,
                      .score = CountOf(battle.score(), id),
                      .kills = CountOf(battle.kills(), id),
                      .towers = CountOf(battle.towers(), id),
                      .waiting = CountOf(battle.waiting(), id)});
  }
  std::ranges::stable_sort(ranked, std::ranges::greater(), &Rank::score);
  return ranked;
}

void DrawBattleBoard(const protocol::Battle& battle, const Content& content,
                     const Box& place) {
  const std::map<uint32_t, factions::Faction>& factions = content.factions;
  ImDrawList* draw = ImGui::GetBackgroundDrawList();
  const Fonts& fonts = GetFonts();
  const std::vector<Rank> ranked = Ranked(battle, factions);
  const float factions_across =
      static_cast<float>(std::max<std::size_t>(ranked.size(), 2));
  const float faction_width = std::min(
      Ui(kFactionWidth), (place.max.x - place.min.x) / factions_across);
  const float width = faction_width * factions_across;
  const ImVec2 min{(place.min.x + place.max.x - width) / 2.0f, place.min.y};
  const bool lobby = battle.lobby() > 0;
  const ImVec2 max{min.x + width, place.max.y};
  looks::Dusk(min, max, 0.7f);

  const std::string name = LandName(Lands()[BattleLand()].name);
  const std::string title =
      lobby ? absl::StrCat(absl::Substitute(Tr("$0 lobby"), name), "  ",
                           TimeLeft(battle.lobby()))
            : absl::StrCat(name, "  ", TimeLeft(battle.left()));
  const float titled = looks::Extent(fonts.title, Ui(27.0f), title).x;
  looks::Write(draw, fonts.title, Ui(27.0f),
               {(min.x + max.x - titled) / 2.0f, min.y - Ui(6.0f)},
               looks::kOchre, title);

  float left =
      min.x +
      (width - faction_width * static_cast<float>(ranked.size())) / 2.0f;
  for (const Rank& rank : ranked) {
    DrawFaction(draw, left, left + faction_width, min.y + Ui(30.0f), rank,
                factions.at(rank.faction), lobby);
    left += faction_width;
  }
}

// Two names around "vs", their kills around crossed blades, and a bar that the
// guild ahead pushes back:
//
//   Night Watch  vs  Lake Company
//            12  x  9
//   ==================-----------
//              24:58
void DrawWarBoard(const protocol::Guild& yours, uint32_t left,
                  const Box& place) {
  constexpr float kPad = 16.0f;
  constexpr float kName = 28.0f;
  constexpr float kScore = 72.0f;
  constexpr float kVersus = 36.0f;
  constexpr float kClock = 32.0f;
  // From the middle to a name and to a score.
  constexpr float kToName = 30.0f;
  constexpr float kToScore = 34.0f;
  constexpr float kNarrowest = 130.0f;
  // Middles of the rows, from the top.
  constexpr float kNames = 16.0f;
  constexpr float kScores = 62.0f;
  constexpr float kBar = 105.0f;
  constexpr float kClocks = 130.0f;

  struct Side {
    std::string score;
    const std::string& name;
    ImU32 color;
    // Which way it goes from the middle.
    float way;
  };
  const protocol::GuildWar& war = yours.war();
  const std::array<Side, 2> sides{
      Side{absl::StrCat(war.kills()), yours.name(), looks::kOurSide, -1.0f},
      Side{absl::StrCat(war.enemy_kills()), war.enemy(), looks::kTheirSide,
           1.0f}};
  const Fonts& fonts = GetFonts();
  ImDrawList* draw = ImGui::GetBackgroundDrawList();

  float name = Ui(kName);
  float half = Ui(kNarrowest);
  for (const Side& side : sides) {
    half = std::max(half,
                    Ui(kToName) + looks::Extent(fonts.bold, name, side.name).x);
  }
  // Long names shrink to the room.
  const float most = (place.max.x - place.min.x) / 2.0f - Ui(kPad);
  if (half > most) {
    name *= (most - Ui(kToName)) / (half - Ui(kToName));
    half = most;
  }
  const float middle = place.min.x + Ui(kPad) + half;
  const auto row = [&](float down) { return place.min.y + Ui(down); };
  looks::Dusk({place.min.x, place.min.y},
              {middle + half + Ui(kPad), place.max.y}, 0.7f);

  const auto write = [&](ImFont* font, float size, float way, float away,
                         float down, ImU32 color, const std::string& text) {
    const ImVec2 extent = looks::Extent(font, size, text);
    const float from = way < 0.0f ? -extent.x : 0.0f;
    looks::Write(draw, font, size,
                 {middle + way * away + from, row(down) - extent.y / 2.0f},
                 color, text);
  };
  for (const Side& side : sides) {
    write(fonts.bold, name, side.way, Ui(kToName), kNames, side.color,
          side.name);
    write(fonts.title, Ui(kScore), side.way, Ui(kToScore), kScores,
          looks::kBone, side.score);
  }
  const auto centred = [&](float size, float down, const std::string& text) {
    write(fonts.title, size, -1.0f,
          -looks::Extent(fonts.title, size, text).x / 2.0f, down, looks::kOchre,
          text);
  };
  // Translators: Between the names of two guilds at war, as in a match.
  centred(Ui(kVersus), kNames, Tr("vs"));
  centred(Ui(kClock), kClocks, TimeLeft(left));
  looks::DrawBlades(draw, {middle, row(kScores)}, Ui(38.0f), looks::kOchre);

  const uint32_t kills = war.kills() + war.enemy_kills();
  const float ours =
      kills > 0 ? static_cast<float>(war.kills()) / static_cast<float>(kills)
                : 0.5f;
  looks::Balance(draw, {middle - half, row(kBar) - Ui(5.0f)},
                 {middle + half, row(kBar) + Ui(5.0f)}, ours, 714,
                 looks::kOurSide, looks::kTheirSide);
}

std::string ProgressOf(const dungeon::Stage& stage,
                       const protocol::Dungeon& dungeon) {
  const bool devices = stage.devices_size() > 0;
  const int all =
      devices ? stage.devices_size() : static_cast<int>(stage.count());
  if (all < 2) {
    return {};
  }
  const int done = devices ? std::popcount(dungeon.lit())
                           : static_cast<int>(dungeon.killed());
  return absl::StrCat(std::min(done, all), " / ", all);
}

void DrawDungeonBoard(const protocol::Dungeon& dungeon, const world::Land& land,
                      const Box& place) {
  constexpr float kTime = 60.0f;
  constexpr float kGoal = 26.0f;
  constexpr float kPad = 16.0f;
  constexpr float kWidest = 360.0f;
  const Fonts& fonts = GetFonts();
  std::vector<Line> lines{{.font = fonts.title,
                           .size = Ui(kTitle),
                           .color = looks::kOchre,
                           .text = LandName(land.name())},
                          {.font = fonts.bold,
                           .size = Ui(kTime),
                           .color = looks::kBone,
                           .text = HoursLeft(dungeon.left())}};
  Line goal{
      .font = fonts.bold, .size = Ui(kGoal), .color = looks::kBone, .text = {}};
  Line progress{.font = fonts.title,
                .size = Ui(kGoal),
                .color = looks::kOchre,
                .text = {}};
  const auto cleared = static_cast<int>(dungeon.cleared());
  if (cleared < land.stages_size()) {
    goal.text = GoalOf(land.stages(cleared));
    progress.text = ProgressOf(land.stages(cleared), dungeon);
  } else if (land.stages_size() > 0) {
    // Translators: On the board of a dungeon whose bosses are all defeated.
    goal.text = Tr("Cleared");
  }
  Wrap(goal, std::min(Ui(kWidest), place.max.x - place.min.x - 2 * Ui(kPad)),
       lines);
  if (!progress.text.empty()) {
    lines.push_back(progress);
  }

  // Of the widest time, which keeps the smoke still while the numbers change.
  float across = looks::Extent(fonts.bold, Ui(kTime), "00:00:00").x;
  float down = 0.0f;
  for (const Line& line : lines) {
    const ImVec2 size = looks::Extent(line.font, line.size, line.text);
    across = std::max(across, size.x);
    down += size.y;
  }
  across += 2.0f * Ui(kPad);
  looks::Dusk({place.min.x, place.min.y},
              {place.min.x + across, place.min.y + down + Ui(kPad)}, 0.7f);
  float top = place.min.y + Ui(kPad / 2.0f);
  for (const Line& line : lines) {
    const ImVec2 size = looks::Extent(line.font, line.size, line.text);
    looks::Write(ImGui::GetBackgroundDrawList(), line.font, line.size,
                 {place.min.x + (across - size.x) / 2.0f, top}, line.color,
                 line.text);
    top += size.y;
  }
}

}  // namespace nanommo
