#include "client/figures/combat_text.h"

#include <algorithm>
#include <array>
#include <cfloat>
#include <cmath>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include <imgui.h>
#include <imgui_internal.h>
#include <raymath.h>
#include "absl/strings/substitute.h"

#include "client/figures/nameplates.h"
#include "client/i18n/translations.h"
#include "client/ui/looks/carve.h"
#include "client/ui/looks/dark.h"
#include "client/ui/looks/fight.h"
#include "client/ui/looks/grounds.h"
#include "client/ui/looks/hand.h"
#include "client/ui/theme.h"

namespace nanommo {

namespace {

constexpr Color kHit = {255, 255, 255, 255};
constexpr Color kHurt = {235, 70, 60, 255};
constexpr Color kHeal = {90, 220, 90, 255};
constexpr Color kLevel = {255, 205, 60, 255};

constexpr float kTheirs = 0.7f;
constexpr float kLevelScale = 1.5f;

// In meters over the figure's nameplate.
constexpr float kStart = 0.4f;
constexpr float kRise = 1.2f;

// As shares of a monster's height.
constexpr float kBesideFrom = 0.45f;
constexpr float kCutAt = 0.62f;

// In points from the middle of a monster, yours to the right of it.
constexpr std::array<ImVec2, 3> kYourPlaces = {
    {{100.0f, 19.0f}, {192.0f, 16.0f}, {144.0f, -41.0f}}};
constexpr std::array<float, 3> kTheirPlaces = {-48.0f, -128.0f, -88.0f};

// Radians. Another count than the places, for twelve different cuts in a row.
constexpr std::array<float, 4> kLeans = {-0.36f, 0.26f, -0.14f, 0.4f};

// Points. Few sizes, since the font is rasterized for each of them.
constexpr std::array<float, 4> kYourSizes = {43.0f, 50.0f, 58.0f, 68.0f};
constexpr float kYourOther = 42.0f;
constexpr float kTheirSize = 27.0f;

constexpr int kOutline = 10;

// Seconds.
constexpr float kLands = 0.09f;
constexpr float kSettles = 0.18f;
constexpr float kHolds = 0.3f;
constexpr float kCutSettles = 0.13f;
constexpr float kCutFades = 0.8f;
// Of a hit whose place a newer one takes, at the latest.
constexpr float kLeaves = 0.1f;

// Points a second.
constexpr float kCutRises = 26.0f;

// Share of a new hit in the average of your hits.
constexpr float kNewest = 0.2f;

// From the top of a digit to its foot.
struct Inks {
  ImU32 top;
  ImU32 foot;
};

constexpr Inks kLevelInks = {IM_COL32(250, 241, 218, 255),
                             IM_COL32(226, 178, 92, 255)};
constexpr Inks kHurtInks = {IM_COL32(236, 132, 108, 255),
                            IM_COL32(176, 40, 38, 255)};
constexpr Inks kHealInks = {IM_COL32(216, 232, 182, 255),
                            IM_COL32(104, 156, 84, 255)};

ImU32 InkOf(const Color& color) {
  if (ColorIsEqual(color, kHurt)) {
    return looks::kRed;
  }
  return ColorIsEqual(color, kHeal) ? looks::kGreen : looks::kBone;
}

Inks InksOf(const Popup& popup) {
  if (ColorIsEqual(popup.color, kHurt)) {
    return kHurtInks;
  }
  return ColorIsEqual(popup.color, kHeal) ? kHealInks : kLevelInks;
}

float SizeOf(const Popup& popup) {
  if (popup.scale < 1.0f) {
    return kTheirSize;
  }
  if (!popup.monster) {
    return kYourOther * popup.scale;
  }
  const auto last = static_cast<float>(kYourSizes.size() - 1);
  return kYourSizes[static_cast<size_t>(std::lround(popup.heavy * last))];
}

// Scales what was drawn since the vertex `from` around a point. Text at a size
// of each frame would be rasterized anew for each.
void Scale(ImDrawList* draw, int from, ImVec2 around, float scale) {
  for (int i = from; i < draw->VtxBuffer.Size; ++i) {
    ImVec2& at = draw->VtxBuffer[i].pos;
    at = {around.x + scale * (at.x - around.x),
          around.y + scale * (at.y - around.y)};
  }
}

// Turns and scales what was drawn since the vertex `from`, with the middle of
// its bounds on `middle`. The line of a font has more room over its digits than
// under them.
void Center(ImDrawList* draw, int from, ImVec2 middle, float radians,
            float scale) {
  ImRect bounds(FLT_MAX, FLT_MAX, -FLT_MAX, -FLT_MAX);
  for (int i = from; i < draw->VtxBuffer.Size; ++i) {
    bounds.Add(draw->VtxBuffer[i].pos);
  }
  const ImVec2 center = bounds.GetCenter();
  const float along = scale * std::cos(radians);
  const float across = scale * std::sin(radians);
  for (int i = from; i < draw->VtxBuffer.Size; ++i) {
    ImVec2& at = draw->VtxBuffer[i].pos;
    const ImVec2 out{at.x - center.x, at.y - center.y};
    at = {middle.x + along * out.x - across * out.y,
          middle.y + across * out.x + along * out.y};
  }
}

void WriteOutline(ImDrawList* draw, ImFont* font, float tall, ImVec2 corner,
                  float shown, const std::string& text) {
  const float reach = 0.042f * tall;
  for (int i = 0; i < kOutline; ++i) {
    const float turn = 2.0f * PI * static_cast<float>(i) / kOutline;
    looks::Write(
        draw, font, tall,
        {corner.x + reach * std::cos(turn), corner.y + reach * std::sin(turn)},
        Faded(looks::kInk, shown), text);
  }
}

void DrawNumber(ImDrawList* draw, const Popup& popup, const PopupPose& pose,
                Vector2 at) {
  const bool yours = popup.scale >= 1.0f;
  const float tall = std::round(Ui(SizeOf(popup)));
  ImFont* font = yours ? GetFonts().bold : GetFonts().number;
  const ImVec2 extent = looks::Extent(font, tall, popup.text);
  const ImVec2 corner{at.x - extent.x / 2.0f, at.y - extent.y};
  const int first = draw->VtxBuffer.Size;
  if (yours) {
    looks::Write(draw, font, tall, {corner.x, corner.y + 0.1f * tall},
                 Faded(looks::kInk, 0.4f * pose.shown), popup.text);
    WriteOutline(draw, font, tall, corner, pose.shown, popup.text);
    const Inks inks = InksOf(popup);
    const int top = draw->VtxBuffer.Size;
    looks::Write(draw, font, tall, corner, Faded(inks.top, pose.shown),
                 popup.text);
    // The digits are the middle of their line.
    ImGui::ShadeVertsLinearColorGradientKeepAlpha(
        draw, top, draw->VtxBuffer.Size, {corner.x, corner.y + 0.3f * extent.y},
        {corner.x, corner.y + 0.78f * extent.y}, inks.top, inks.foot);
  } else {
    looks::WriteCut(draw, font, tall, corner,
                    Faded(InkOf(popup.color), pose.shown),
                    Faded(looks::kInk, pose.shown), Ui(3.2f), popup.text);
  }
  Scale(draw, first, {at.x, at.y - extent.y / 2.0f}, pose.scale);
}

// Channels of the draw list. A cut goes under the numbers of all hits.
enum Layer : int { kCuts, kNumbers, kLayers };

// `beside` is on the middle of the monster, at kCutAt of its height.
void DrawHit(ImDrawList* draw, ImDrawListSplitter& layers, const Popup& popup,
             const PopupPose& pose, Vector2 beside) {
  const ImVec2& place = kYourPlaces[popup.turn % kYourPlaces.size()];
  const float lean = kLeans[popup.turn % kLeans.size()];
  const ImVec2 middle{beside.x + Ui(place.x),
                      beside.y + Ui(place.y - kCutRises * popup.age)};
  layers.SetCurrentChannel(draw, kCuts);
  looks::DrawSlash(draw,
                   {.middle = middle,
                    .lean = lean,
                    .heavy = popup.heavy,
                    .seed = popup.turn + 3u},
                   popup.age);
  layers.SetCurrentChannel(draw, kNumbers);
  ImFont* font = GetFonts().number;
  const float tall = std::round(Ui(SizeOf(popup)));
  const int first = draw->VtxBuffer.Size;
  WriteOutline(draw, font, tall, middle, pose.shown, popup.text);
  looks::Write(draw, font, tall, middle, Faded(looks::kChalk, pose.shown),
               popup.text);
  Center(draw, first, middle, lean, pose.scale);
}

}  // namespace

bool OnCut(const Popup& popup) { return popup.monster && popup.scale >= 1.0f; }

PopupPose PoseOf(const Popup& popup) {
  PopupPose pose;
  if (OnCut(popup)) {
    const float left = std::max(1.0f - popup.age / kCutSettles, 0.0f);
    pose.scale = 1.0f + 0.5f * left * left;
    pose.shown = std::clamp(
        (looks::kSlashes - popup.age) / (looks::kSlashes - kCutFades), 0.0f,
        1.0f);
    return pose;
  }
  const float share = popup.age / CombatText::kLife;
  pose.shown = std::clamp((1.0f - share) * 8.0f, 0.0f, 1.0f);
  if (popup.scale < 1.0f) {
    pose.rise = kRise * share;
    return pose;
  }
  if (popup.age < kLands) {
    const float left = 1.0f - popup.age / kLands;
    pose.scale = 0.94f + 0.31f * left * left;
  } else if (popup.age < kSettles) {
    pose.scale = 0.94f + 0.06f * (popup.age - kLands) / (kSettles - kLands);
  } else {
    pose.scale = 1.0f - 0.15f * share * share;
  }
  const float gone =
      std::max(popup.age - kHolds, 0.0f) / (CombatText::kLife - kHolds);
  pose.rise = kRise * gone * (2.0f - gone);
  return pose;
}

void CombatText::Add(const protocol::Event& event, uint32_t you) {
  Popup popup{.unit = event.player(),
              .scale = event.player() == you ? 1.0f : kTheirs};
  switch (event.kind()) {
    case protocol::EVENT_HIT:
      popup.text = std::to_string(event.amount());
      popup.unit = event.monster();
      popup.monster = true;
      popup.color = kHit;
      popup.turn = event.player() == you ? yours_++ : theirs_++;
      if (event.player() == you) {
        LeavePlaceTo(popup);
        const auto amount = static_cast<float>(event.amount());
        if (usual_ > 0.0f) {
          popup.heavy = std::clamp(amount / usual_ - 1.15f, 0.0f, 1.0f);
          usual_ = std::lerp(usual_, amount, kNewest);
        } else {
          usual_ = amount;
        }
      }
      break;
    case protocol::EVENT_HURT:
      popup.text = "-" + std::to_string(event.amount());
      popup.color = kHurt;
      break;
    case protocol::EVENT_HEAL:
      popup.text = "+" + std::to_string(event.amount());
      popup.color = kHeal;
      break;
    case protocol::EVENT_LEVEL:
      popup.text = absl::Substitute(Tr("Level $0"), event.amount());
      popup.color = kLevel;
      popup.scale *= kLevelScale;
      break;
    default:
      return;
  }
  popups_.push_back(std::move(popup));
}

void CombatText::LeavePlaceTo(const Popup& hit) {
  for (Popup& popup : popups_) {
    if (OnCut(popup) && popup.unit == hit.unit &&
        (hit.turn - popup.turn) % kYourPlaces.size() == 0) {
      popup.age = std::max(popup.age, looks::kSlashes - kLeaves);
    }
  }
}

void CombatText::Update(float seconds) {
  for (Popup& popup : popups_) {
    popup.age += seconds;
  }
  std::erase_if(popups_, [](const Popup& popup) { return popup.age >= kLife; });
}

void DrawCombatText(const CombatText& text, const std::vector<Figure>& figures,
                    const Camera3D& camera) {
  ImDrawList* draw = ImGui::GetBackgroundDrawList();
  const Vector3 forward =
      Vector3Normalize(Vector3Subtract(camera.target, camera.position));
  ImDrawListSplitter layers;
  layers.Split(draw, kLayers);
  layers.SetCurrentChannel(draw, kNumbers);
  for (const Popup& popup : text.popups()) {
    const auto figure =
        std::ranges::find_if(figures, [&popup](const Figure& figure) {
          return figure.id == popup.unit && figure.monster == popup.monster &&
                 !figure.npc;
        });
    if (figure == figures.end()) {
      continue;
    }
    const PopupPose pose = PoseOf(popup);
    // They're beside a monster, clear of its frame at the top.
    const bool beside = figure->monster;
    const bool cut = OnCut(popup);
    const float start =
        cut ? kCutAt * Above(*figure)
            : Above(*figure) * (beside ? kBesideFrom : 1.0f) + kStart;
    const Vector3 over{figure->position.x,
                       figure->position.y + start + pose.rise,
                       figure->position.z};
    if (Vector3DotProduct(Vector3Subtract(over, camera.position), forward) <=
        0.0f) {
      continue;
    }
    Vector2 at = GetWorldToScreen(over, camera);
    if (cut) {
      DrawHit(draw, layers, popup, pose, at);
      continue;
    }
    if (beside) {
      at.x += Ui(kTheirPlaces[popup.turn % kTheirPlaces.size()]);
    }
    DrawNumber(draw, popup, pose, at);
  }
  layers.Merge(draw);
}

}  // namespace nanommo
