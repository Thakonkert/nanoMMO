#include "client/ui/map.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <imgui.h>
#include <raylib.h>
#include "absl/strings/str_cat.h"
#include "absl/strings/substitute.h"

#include "client/i18n/names.h"
#include "client/i18n/translations.h"
#include "client/scenery/atmosphere.h"
#include "client/ui/looks/carve.h"
#include "client/ui/looks/chart.h"
#include "client/ui/looks/dark.h"
#include "client/ui/theme.h"

namespace nanommo {

namespace {

// How much larger the map of a land is than the view, to crop the sea at its
// edges.
constexpr float kCropped = 1.12f;

looks::ChartView ChartOf(const MapView& view, ImVec2 min, ImVec2 max) {
  return {.on = view,
          .way = [view](float x, float z) { return view.Way(x, z); },
          .min = min,
          .max = max};
}

void DrawSquare(ImDrawList* draw, const Texture2D& texture, Place middle,
                float half, const MapView& view) {
  const auto corner = [&](float x, float z) {
    return view(middle.x + x * half, middle.z + z * half);
  };
  draw->AddImageQuad(static_cast<ImTextureID>(texture.id), corner(-1.0f, -1.0f),
                     corner(1.0f, -1.0f), corner(1.0f, 1.0f),
                     corner(-1.0f, 1.0f));
}

}  // namespace

LandMap::~LandMap() {
  DropSheets();
  DropCastles(0);
}

void LandMap::DropSheets() {
  for (const Sheet& sheet : sheets_) {
    UnloadRenderTexture(sheet.print);
  }
  sheets_.clear();
}

looks::ChartMarks LandMap::MarksOf(uint32_t target,
                                   std::optional<Vector3> destination,
                                   const std::vector<Banner>& standards,
                                   bool all) const {
  std::vector<looks::ChartSite> sites;
  for (const Sheet& sheet : sheets_) {
    looks::ChartSite& site = sites.emplace_back(sheet.site);
    site.town = site.town.empty() ? "" : TownName(site.town);
    site.crossing = site.crossing.empty() ? "" : CrossingName(site.crossing);
  }
  return {.sites = std::move(sites),
          .target = target,
          .destination = destination,
          .pin = pin_,
          .standards = &standards,
          .party = party_,
          .level = level_,
          .all = all,
          .far = all && wide_ < 0.7f};
}

void LandMap::Build(const Terrain& terrain, int land,
                    const world::Land& entry) {
  DropSheets();
  DropCastles(0);
  level_.reset();
  Add(terrain, land, entry);
  Show(terrain, land);
}

void LandMap::Add(const Terrain& terrain, int land, const world::Land& entry) {
  sheets_.push_back({.site = {.land = land,
                              .middle = terrain.middle(),
                              .town = entry.town().name(),
                              .town_radius = terrain.town(),
                              .crossing = entry.crossing().name(),
                              .crossing_at = terrain.shape().crossing},
                     .half = terrain.half_size(),
                     .print = looks::CutLand(
                         terrain, entry, LookOf(land).sea.emission > 0.0f)});
  if (terrain.castle() != nullptr) {
    ShowCastle(terrain, level_);
  }
}

void LandMap::Show(const Terrain& terrain, int land) {
  land_ = land;
  land_middle_ = terrain.middle();
  half_ = terrain.half_size();
  wide_ = 1.0f;
  middle_ = land_middle_;
  moved_ = false;
}

void LandMap::DropCastles(std::size_t kept) {
  while (castles_.size() > kept) {
    UnloadRenderTexture(castles_.back().sheet);
    castles_.pop_back();
  }
}

void LandMap::ShowCastle(const Terrain& terrain, std::optional<float> level) {
  constexpr std::size_t kKept = 5;
  auto print = std::ranges::find(castles_, level, &looks::CastlePrint::level);
  if (print == castles_.end()) {
    if (terrain.castle() == nullptr) {
      return;
    }
    DropCastles(kKept - 1);
    castles_.push_back(looks::CutCastle(terrain, level));
    print = castles_.end() - 1;
  }
  std::rotate(castles_.begin(), print, print + 1);
}

void LandMap::Follow(const Terrain& terrain,
                     const std::vector<Figure>& figures) {
  const auto you = std::ranges::find_if(figures, &Figure::you);
  if (castles_.empty() || you == figures.end()) {
    return;
  }
  const std::optional<float> level =
      terrain.castle() != nullptr ? looks::LevelAt(terrain, you->position)
                                  : std::nullopt;
  if (level == level_) {
    return;
  }
  level_ = level;
  ShowCastle(terrain, level_);
}

void LandMap::DrawSheets(ImDrawList* draw, const MapView& view, ImVec2 min,
                         ImVec2 max) const {
  draw->PushClipRect(min, max, true);
  for (const Sheet& sheet : sheets_) {
    DrawSquare(draw, sheet.print.texture, sheet.site.middle, sheet.half, view);
  }
  if (!castles_.empty()) {
    const looks::CastlePrint& castle = castles_.front();
    DrawSquare(draw, castle.sheet.texture, castle.middle, castle.half, view);
  }
  draw->PopClipRect();
}

void LandMap::set_zoom(int zoom) {
  zoom_ = std::clamp(zoom, 0, static_cast<int>(kZooms.size()) - 1);
}

bool LandMap::DrawMinimap(const std::vector<Figure>& figures, uint32_t target,
                          std::optional<Vector3> destination, float heading,
                          MinimapTurn turn, Vector2 top_left,
                          float radius_points,
                          const std::vector<Banner>& standards) {
  const auto you = std::ranges::find_if(figures, &Figure::you);
  if (sheets_.empty() || you == figures.end()) {
    bottom_ = 0.0f;
    return false;
  }
  const float radius = Ui(radius_points);
  const ImVec2 size{2.0f * radius, 2.0f * radius};
  ImGui::SetNextWindowPos({top_left.x, top_left.y}, ImGuiCond_Always);
  ImGui::SetNextWindowSize(size);
  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {0.0f, 0.0f});
  ImGui::Begin("Minimap", nullptr,
               ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                   ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoNav |
                   ImGuiWindowFlags_NoFocusOnAppearing |
                   ImGuiWindowFlags_NoSavedSettings |
                   ImGuiWindowFlags_NoBringToFrontOnFocus);
  ImGui::PopStyleVar();
  ImDrawList* draw = ImGui::GetWindowDrawList();
  const ImVec2 corner = ImGui::GetWindowPos();
  const ImVec2 centre{corner.x + size.x / 2.0f, corner.y + radius};
  bottom_ = corner.y + size.y + Ui(8.0f);

  const float around = kZooms[zoom_];
  const MapView view{.centre = {you->position.x, you->position.z},
                     .origin = centre,
                     .scale = radius / around,
                     .turn = turn == MinimapTurn::kWithCamera ? heading : 0.0f};
  const ImVec2 max{corner.x + size.x, corner.y + size.y};
  draw->PushClipRectFullScreen();
  looks::Dusk(corner, max, 0.8f);
  {
    const looks::Chalked chalked(draw, true);
    DrawSheets(draw, view, corner, max);
  }
  {
    const looks::Chalked chalked(draw, false);
    draw->PushClipRect(corner, max, true);
    looks::DrawChartMarks(draw, ChartOf(view, corner, max), figures,
                          MarksOf(target, destination, standards, false));
    draw->PopClipRect();
  }
  // Half outside the smoke.
  looks::DrawNorth(draw, corner, max, -view.turn, Ui(12.0f));
  draw->PopClipRect();

  ImGui::SetCursorScreenPos({centre.x - radius, centre.y - radius});
  ImGui::InvisibleButton("##disc", {radius * 2.0f, radius * 2.0f});
  if (ImGui::IsItemHovered() && ImGui::GetIO().MouseWheel != 0.0f) {
    set_zoom(zoom_ + (ImGui::GetIO().MouseWheel > 0.0f ? -1 : 1));
  }
  const bool map = ImGui::IsItemHovered() &&
                   ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left);
  FadeWhenLeftAlone();
  ImGui::End();
  return map;
}

void LandMap::KeepOnLand() {
  Place least = land_middle_;
  Place most = land_middle_;
  for (const Sheet& sheet : sheets_) {
    const Place& middle = sheet.site.middle;
    least = {.x = std::min(least.x, middle.x),
             .z = std::min(least.z, middle.z)};
    most = {.x = std::max(most.x, middle.x), .z = std::max(most.z, middle.z)};
  }
  // The middle of the row where all of it fits.
  const auto kept = [room = half_ - half_ / wide_](float at, float from,
                                                   float to) {
    return from - room < to + room ? std::clamp(at, from - room, to + room)
                                   : (from + to) / 2.0f;
  };
  middle_ = {.x = kept(middle_.x, least.x, most.x),
             .z = kept(middle_.z, least.z, most.z)};
}

void LandMap::Zoom(float by, ImVec2 at, ImVec2 origin, float across) {
  const float before = across * wide_ / (2.0f * half_);
  const Place under{.x = middle_.x + (at.x - origin.x) / before,
                    .z = middle_.z + (at.y - origin.y) / before};
  const float least =
      sheets_.size() > 1
          ? 1.0f / (kCropped * static_cast<float>(sheets_.size()))
          : 1.0f;
  wide_ = std::clamp(wide_ * by, least, kWidest);
  moved_ = true;
  const float after = across * wide_ / (2.0f * half_);
  middle_ = {.x = under.x - (at.x - origin.x) / after,
             .z = under.z - (at.y - origin.y) / after};
  KeepOnLand();
}

void LandMap::BuildPage(const MenuPage& page,
                        const std::vector<Figure>& figures, float wheel) {
  ImDrawList* draw = ImGui::GetWindowDrawList();
  const Fonts& fonts = GetFonts();
  const std::string land(LandName(Lands()[land_].name));
  if (sheets_.empty() || !Lands()[land_].minimap) {
    looks::Say(draw, fonts.title, Ui(page.small ? 36.0f : 60.0f), page.min,
               looks::kChalk, LandTitle(Lands()[land_]));
    looks::Say(draw, fonts.text, Ui(20.0f),
               {page.min.x, page.min.y + Ui(page.small ? 50.0f : 84.0f)},
               looks::kAsh, Tr("Nobody has drawn a map of this land."));
    return;
  }
  const float out = Ui(10.0f);
  const ImVec2 min{page.min.x + (page.small ? page.wide() * 0.3f : Ui(380.0f)),
                   page.min.y + out};
  const ImVec2 max{page.max.x - out,
                   page.max.y + Ui(page.small ? 40.0f : 56.0f)};
  const float across = (max.y - min.y) * kCropped;
  const ImVec2 origin{(min.x + max.x) / 2.0f, (min.y + max.y) / 2.0f};
  ImGui::SetCursorScreenPos(min);
  ImGui::PushItemFlag(ImGuiItemFlags_NoTabStop, true);
  ImGui::InvisibleButton("##land", {max.x - min.x, max.y - min.y});
  ImGui::PopItemFlag();
  const bool hovered = ImGui::IsItemHovered();
  const ImVec2 mouse = ImGui::GetMousePos();
  const auto you = std::ranges::find_if(figures, &Figure::you);
  if (sheets_.size() > 1 && !moved_ && you != figures.end()) {
    middle_ = {.x = you->position.x, .z = you->position.z};
    KeepOnLand();
  }
  if (hovered && wheel != 0.0f) {
    Zoom(std::pow(1.25f, wheel), mouse, origin, across);
  }
  const float scale = across * wide_ / (2.0f * half_);
  if (ImGui::IsItemActivated()) {
    dragged_ = false;
  }
  if (ImGui::IsItemActive() && ImGui::IsMouseDragging(ImGuiMouseButton_Left)) {
    dragged_ = true;
    moved_ = true;
    const ImVec2 by = ImGui::GetIO().MouseDelta;
    middle_.x -= by.x / scale;
    middle_.z -= by.y / scale;
    KeepOnLand();
  }
  if (ImGui::IsItemDeactivated() && hovered && !dragged_) {
    walk_ = Place{.x = middle_.x + (mouse.x - origin.x) / scale,
                  .z = middle_.z + (mouse.y - origin.y) / scale};
  }
  const MapView view{.centre = middle_, .origin = origin, .scale = scale};
  {
    const looks::Chalked chalked(draw, true);
    DrawSheets(draw, view, min, max);
  }
  {
    const looks::Chalked chalked(draw, false);
    draw->PushClipRect(min, max, true);
    looks::DrawChartMarks(
        draw, ChartOf(view, min, max), figures,
        MarksOf(marked_.target, marked_.destination, marked_.standards, true));
    draw->PopClipRect();
  }
  looks::DrawNorth(draw, min, max, 0.0f, Ui(-20.0f));

  float y = page.min.y;
  y += looks::Say(draw, fonts.title, Ui(page.small ? 36.0f : 60.0f),
                  {page.min.x, y}, looks::kChalk, land);
  if (you != figures.end()) {
    const float x = you->position.x - land_middle_.x;
    const float z = you->position.z - land_middle_.z;
    const std::string place =
        absl::StrCat("x ", static_cast<int>(std::lround(x)), "   z ",
                     static_cast<int>(std::lround(z)));
    y += looks::Say(draw, fonts.text, Ui(19.0f), {page.min.x, y + Ui(2.0f)},
                    looks::kAsh, place) +
         Ui(page.small ? 10.0f : 26.0f);
    ImGui::SetCursorScreenPos({page.min.x, y});
    share_ = GameButton("Share where you stand");
    y += Ui(kButtonHeight) + Ui(page.small ? 8.0f : 34.0f);
  }
  if (!page.small) {
    looks::Say(draw, fonts.text, Ui(17.0f), {page.min.x, y}, looks::kAsh,
               Tr("Click a place to walk there. Drag the map to move it, and "
                  "turn the wheel to come closer."),
               Ui(300.0f));
  }
}

}  // namespace nanommo
