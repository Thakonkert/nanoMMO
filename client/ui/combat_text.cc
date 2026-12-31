#include "client/ui/combat_text.h"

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
#include "absl/strings/str_cat.h"
#include "absl/strings/substitute.h"

#include "client/i18n/translations.h"
#include "client/ui/looks/carve.h"
#include "client/ui/looks/grounds.h"
#include "client/ui/looks/hand.h"
#include "client/ui/nameplates.h"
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

// As shares of a figure's height.
constexpr float kBesideFrom = 0.45f;
constexpr float kYoursFrom = 0.72f;

// In points from the middle of a figure, yours to the right of it.
constexpr std::array<ImVec2, 3> kYourPlaces = {
    {{84.0f, 12.0f}, {182.0f, 0.0f}, {132.0f, -72.0f}}};
constexpr std::array<float, 3> kTheirPlaces = {-48.0f, -128.0f, -88.0f};

// Points. Few sizes, since the font is rasterized for each of them.
constexpr std::array<float, 4> kYourSizes = {50.0f, 58.0f, 68.0f, 80.0f};
constexpr float kYourOther = 47.0f;
constexpr float kTheirSize = 29.0f;
constexpr float kYourCritical = 92.0f;
constexpr float kTheirCritical = 38.0f;
constexpr float kMissed = 42.0f;
constexpr float kTheirMissed = 25.0f;

// Points. How far your hits rise.
constexpr float kYoursRise = 62.0f;

constexpr int kOutline = 10;

// Seconds.
constexpr float kLands = 0.09f;
constexpr float kSettles = 0.18f;
constexpr float kHolds = 0.3f;
constexpr float kYoursSettle = 0.13f;
constexpr float kYoursFade = 0.75f;
// Of a hit whose place a newer one takes, at the latest.
constexpr float kLeaves = 0.1f;

// Share of a new hit in the average of your hits.
constexpr float kNewest = 0.2f;

constexpr ImU32 kUsualInk = IM_COL32(252, 246, 232, 255);
constexpr ImU32 kLevelInk = IM_COL32(255, 196, 72, 255);
constexpr ImU32 kCriticalInk = IM_COL32(255, 176, 40, 255);
constexpr ImU32 kMissInk = IM_COL32(204, 198, 184, 255);
constexpr ImU32 kHurtInk = IM_COL32(226, 74, 58, 255);
constexpr ImU32 kHealInk = IM_COL32(150, 206, 104, 255);

bool Critical(const Popup& popup) {
  return popup.result == protocol::HIT_CRITICAL;
}

bool Missed(const Popup& popup) { return popup.result == protocol::HIT_MISSED; }

// The amount, or a word for a miss.
std::string Written(const protocol::Event& event, const char* sign) {
  return event.result() == protocol::HIT_MISSED
             ? std::string(Tr("Miss"))
             : absl::StrCat(sign, event.amount());
}

ImU32 InkOf(const Popup& popup) {
  if (Missed(popup)) {
    return kMissInk;
  }
  if (ColorIsEqual(popup.color, kHurt)) {
    return kHurtInk;
  }
  if (ColorIsEqual(popup.color, kHeal)) {
    return kHealInk;
  }
  if (ColorIsEqual(popup.color, kLevel)) {
    return kLevelInk;
  }
  return Critical(popup) ? kCriticalInk : kUsualInk;
}

float SizeOf(const Popup& popup) {
  if (Missed(popup)) {
    return popup.scale < 1.0f ? kTheirMissed : kMissed;
  }
  if (popup.scale < 1.0f) {
    return Critical(popup) ? kTheirCritical : kTheirSize;
  }
  if (!popup.hit) {
    return kYourOther * popup.scale;
  }
  if (Critical(popup)) {
    return kYourCritical;
  }
  const auto last = static_cast<float>(kYourSizes.size() - 1);
  return kYourSizes[static_cast<size_t>(std::lround(popup.heavy * last))];
}

// Scales what was drawn since the vertex `from`, with the middle of its bounds
// on `middle`. The line of a font has more room over its digits than under
// them, and text at a size of each frame would be rasterized anew for each.
void Center(ImDrawList* draw, int from, ImVec2 middle, float scale) {
  ImRect bounds(FLT_MAX, FLT_MAX, -FLT_MAX, -FLT_MAX);
  for (int i = from; i < draw->VtxBuffer.Size; ++i) {
    bounds.Add(draw->VtxBuffer[i].pos);
  }
  const ImVec2 center = bounds.GetCenter();
  for (int i = from; i < draw->VtxBuffer.Size; ++i) {
    ImVec2& at = draw->VtxBuffer[i].pos;
    at = {middle.x + scale * (at.x - center.x),
          middle.y + scale * (at.y - center.y)};
  }
}

void WriteOutline(ImDrawList* draw, ImFont* font, float tall, ImVec2 corner,
                  float shown, const std::string& text) {
  const float reach = 0.042f * tall;
  // The copies lie over each other, and would outlast the digits in a fade.
  const ImU32 ink = Faded(looks::kInk, shown * shown * shown);
  for (int i = 0; i < kOutline; ++i) {
    const float turn = 2.0f * PI * static_cast<float>(i) / kOutline;
    looks::Write(
        draw, font, tall,
        {corner.x + reach * std::cos(turn), corner.y + reach * std::sin(turn)},
        ink, text);
  }
}

void DrawNumber(ImDrawList* draw, const Popup& popup, const PopupPose& pose,
                ImVec2 middle) {
  ImFont* font = GetFonts().number;
  const float tall = std::round(Ui(SizeOf(popup)));
  const ImU32 ink = Faded(InkOf(popup), pose.shown);
  const int first = draw->VtxBuffer.Size;
  if (popup.scale < 1.0f) {
    looks::WriteCut(draw, font, tall, middle, ink,
                    Faded(looks::kInk, pose.shown), Ui(3.2f), popup.text);
  } else {
    looks::Write(draw, font, tall, {middle.x, middle.y + 0.07f * tall},
                 Faded(looks::kInk, 0.45f * pose.shown), popup.text);
    WriteOutline(draw, font, tall, middle, pose.shown, popup.text);
    looks::Write(draw, font, tall, middle, ink, popup.text);
  }
  Center(draw, first, middle, pose.scale);
}

// Scale of your hit until it has settled at 1.
float Landing(const Popup& popup) {
  if (!Critical(popup)) {
    const float left = std::max(1.0f - popup.age / kYoursSettle, 0.0f);
    return 1.0f + 0.5f * left * left;
  }
  const float share = std::min(popup.age / CombatText::kPops, 1.0f);
  constexpr float kDeepest = 0.6f;
  if (share < kDeepest) {
    const float left = 1.0f - share / kDeepest;
    return 0.9f + 0.9f * left * left;
  }
  return std::lerp(0.9f, 1.0f, (share - kDeepest) / (1.0f - kDeepest));
}

}  // namespace

PopupPose PoseOf(const Popup& popup) {
  PopupPose pose;
  if (popup.hit) {
    const float age = Critical(popup)
                          ? std::max(popup.age - CombatText::kPops, 0.0f)
                          : popup.age;
    const float gone = std::min(age / CombatText::kYours, 1.0f);
    const float fades = std::clamp(
        (age - kYoursFade) / (CombatText::kYours - kYoursFade), 0.0f, 1.0f);
    pose.scale = Landing(popup) - 0.15f * fades;
    pose.shown = 1.0f - fades;
    pose.rise = gone * (2.0f - gone);
    return pose;
  }
  const float share = popup.age / CombatText::kLife;
  pose.shown = std::clamp((1.0f - share) * 8.0f, 0.0f, 1.0f);
  if (popup.scale < 1.0f) {
    pose.rise = share;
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
  pose.rise = gone * (2.0f - gone);
  return pose;
}

void CombatText::Add(const protocol::Event& event, uint32_t you) {
  Popup popup{.unit = event.player(),
              .result = event.result(),
              .scale = event.player() == you ? 1.0f : kTheirs};
  switch (event.kind()) {
    case protocol::EVENT_HIT:
      popup.unit = event.monster();
      popup.monster = true;
      if (event.player() == you) {
        AddYourHit(std::move(popup), event);
        return;
      }
      popup.text = Written(event, "");
      popup.color = kHit;
      popup.turn = theirs_++;
      break;
    case protocol::EVENT_HURT:
      if (event.striker() == you && you != 0) {
        AddYourHit(std::move(popup), event);
        return;
      }
      popup.text = Written(event, "-");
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

void CombatText::AddYourHit(Popup popup, const protocol::Event& event) {
  popup.text = Written(event, "");
  popup.hit = true;
  popup.color = kHit;
  popup.scale = 1.0f;
  popup.turn = yours_++;
  LeavePlaceTo(popup);
  if (popup.result == protocol::HIT_NORMAL) {
    popup.heavy = Weigh(static_cast<float>(event.amount()));
  }
  popups_.push_back(std::move(popup));
}

float CombatText::Weigh(float damage) {
  if (usual_ == 0.0f) {
    usual_ = damage;
    return 0.0f;
  }
  const float heavy = std::clamp(damage / usual_ - 1.15f, 0.0f, 1.0f);
  usual_ = std::lerp(usual_, damage, kNewest);
  return heavy;
}

void CombatText::LeavePlaceTo(const Popup& hit) {
  for (Popup& popup : popups_) {
    if (popup.hit && popup.unit == hit.unit && popup.monster == hit.monster &&
        (hit.turn - popup.turn) % kYourPlaces.size() == 0) {
      popup.age = std::max(popup.age,
                           kYours - kLeaves + (Critical(popup) ? kPops : 0.0f));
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
                    const Camera3D& camera, float shown) {
  if (shown <= 0.0f) {
    return;
  }
  ImDrawList* draw = ImGui::GetBackgroundDrawList();
  const Vector3 forward =
      Vector3Normalize(Vector3Subtract(camera.target, camera.position));
  for (const Popup& popup : text.popups()) {
    const auto figure =
        std::ranges::find_if(figures, [&popup](const Figure& figure) {
          return figure.id == popup.unit && figure.monster == popup.monster &&
                 !figure.npc;
        });
    if (figure == figures.end()) {
      continue;
    }
    PopupPose pose = PoseOf(popup);
    pose.shown *= shown;
    // They're beside a monster, clear of its frame at the top.
    const bool yours = popup.hit;
    const float tall = Above(*figure);
    const float up = yours             ? kYoursFrom * tall
                     : figure->monster ? kBesideFrom * tall + kStart
                                       : tall + kStart;
    const Vector3 over{
        figure->position.x,
        figure->position.y + up + (yours ? 0.0f : kRise * pose.rise),
        figure->position.z};
    if (Vector3DotProduct(Vector3Subtract(over, camera.position), forward) <=
        0.0f) {
      continue;
    }
    const Vector2 on = GetWorldToScreen(over, camera);
    ImVec2 middle{on.x, on.y - Ui(0.5f * SizeOf(popup))};
    if (yours) {
      const ImVec2& place = kYourPlaces[popup.turn % kYourPlaces.size()];
      middle = {on.x + Ui(place.x),
                on.y + Ui(place.y - kYoursRise * pose.rise)};
    } else if (figure->monster) {
      middle.x += Ui(kTheirPlaces[popup.turn % kTheirPlaces.size()]);
    }
    DrawNumber(draw, popup, pose, middle);
  }
}

}  // namespace nanommo
