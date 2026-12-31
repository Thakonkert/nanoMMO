#include "client/ui/login_form.h"

#include <algorithm>
#include <array>
#include <cfloat>
#include <cstdint>
#include <numeric>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include <imgui.h>
#include <raylib.h>
#include "absl/strings/str_cat.h"
#include "google/protobuf/repeated_field.h"

#include "client/i18n/translations.h"
#include "client/platform/device.h"
#include "client/ui/control.h"
#include "client/ui/looks/carve.h"
#include "client/ui/looks/dark.h"
#include "client/ui/looks/slab.h"
#include "client/ui/text_box.h"
#include "client/ui/theme.h"
#include "client/ui/told.h"

namespace nanommo::form {

namespace {

using looks::kAsh;
using looks::kChalk;
using looks::kDust;
using looks::kOchre;
using looks::kPeat;

// The vermilion of the interface, lighter for the thin edge of a field.
constexpr ImU32 kWrong = IM_COL32(248, 156, 128, 255);

// Points at scale 1.
constexpr float kShortScreen = 640.0f;
constexpr float kLinkSize = 18.0f;

bool Focused() { return ImGui::GetIO().NavVisible && ImGui::IsItemFocused(); }

bool Arrow(const char* id, ImVec2 size, float way) {
  ImGui::PushStyleColor(ImGuiCol_NavCursor, IM_COL32_BLACK_TRANS);
  const bool clicked = Control(id, size);
  ImGui::PopStyleColor();
  const ImVec2 min = ImGui::GetItemRectMin();
  const ImVec2 middle{min.x + size.x / 2.0f, min.y + size.y / 2.0f};
  const float half = Ui(5.5f);
  const std::array<ImVec2, 3> points = {
      {{middle.x - way * 0.5f * half, middle.y - half},
       {middle.x + way * 0.5f * half, middle.y},
       {middle.x - way * 0.5f * half, middle.y + half}}};
  ImGui::GetWindowDrawList()->AddPolyline(
      points.data(), static_cast<int>(points.size()), Pointed() ? kOchre : kAsh,
      ImDrawFlags_None, Ui(2.2f));
  return clicked;
}

}  // namespace

bool Tight() { return ImGui::GetIO().DisplaySize.y < Ui(kShortScreen); }

void Space(float points) {
  ImGui::Dummy({1.0f, Ui(Tight() ? 0.55f * points : points)});
}

float WidthLeft() { return ImGui::GetContentRegionAvail().x; }

void Line(ImFont* font, float size, ImU32 color, const std::string& text) {
  const float tall =
      looks::Say(ImGui::GetWindowDrawList(), font, Ui(size),
                 ImGui::GetCursorScreenPos(), color, text, WidthLeft());
  ImGui::Dummy({WidthLeft(), tall});
}

void Heading(const std::string& text) {
  TellTalk(text);
  Line(GetFonts().title, Tight() ? 26.0f : 34.0f, kChalk, text);
  Space(16.0f);
}

bool Pointed() {
  return ImGui::IsItemHovered() || ImGui::IsItemActive() || Focused();
}

bool Field(const char* id, const char* hint, std::span<char> text, bool wrong,
           ImGuiInputTextFlags flags) {
  ImGui::PushStyleColor(ImGuiCol_Text, kChalk);
  ImGui::PushStyleColor(ImGuiCol_TextDisabled, kLink);
  ImGui::PushFont(GetFonts().text, kText);
  ImGui::SetNextItemWidth(WidthLeft());
  const bool done =
      TextBox(id, hint, text, flags | ImGuiInputTextFlags_EnterReturnsTrue,
              {.ground = kPeat,
               .edge = wrong ? kWrong : kDust,
               .padding = Tight() ? 8.0f : 16.0f});
  ImGui::PopFont();
  ImGui::PopStyleColor(2);
  // The ridge under the box.
  Space(4.0f);
  return done;
}

bool MainButton(const char* id, const std::string& text, bool enabled) {
  const ImVec2 size{WidthLeft(), Ui(Tight() ? 46.0f : 54.0f)};
  ImGui::PushStyleColor(ImGuiCol_NavCursor, IM_COL32_BLACK_TRANS);
  const bool clicked = Control(id, size) && enabled;
  ImGui::PopStyleColor();
  const ImVec2 min = ImGui::GetItemRectMin();
  const ImVec2 max = ImGui::GetItemRectMax();
  ImDrawList* draw = ImGui::GetWindowDrawList();
  if (enabled) {
    looks::DrawMainBlock(draw, min, max, looks::SeedAt(min), Pointed());
  } else {
    looks::Block(draw, min, max, looks::SeedAt(min), kPeat);
  }
  ImFont* font = GetFonts().bold;
  float tall = Ui(22.0f);
  const float room = size.x - Ui(28.0f);
  tall *= std::min(
      1.0f, room / font->CalcTextSizeA(tall, FLT_MAX, 0.0f, text.c_str()).x);
  looks::WriteMiddle(draw, font, tall,
                     {(min.x + max.x) / 2.0f, (min.y + max.y) / 2.0f},
                     enabled ? kChalk : kAsh, text);
  return clicked;
}

float LinkWidth(const std::string& text) {
  return GetFonts()
      .text->CalcTextSizeA(Ui(kLinkSize), FLT_MAX, 0.0f, text.c_str())
      .x;
}

bool LinkButton(const Link& link) {
  const float size = Ui(kLinkSize);
  const ImVec2 extent{LinkWidth(link.text), size};
  const float tall = TouchScreen() ? Ui(42.0f) : extent.y + Ui(12.0f);
  ImGui::PushStyleColor(ImGuiCol_NavCursor, IM_COL32_BLACK_TRANS);
  const bool clicked = Control(link.id, {extent.x, tall});
  ImGui::PopStyleColor();
  const ImVec2 min = ImGui::GetItemRectMin();
  const ImVec2 at{min.x, min.y + (tall - extent.y) / 2.0f};
  const bool lit = Pointed();
  ImDrawList* draw = ImGui::GetWindowDrawList();
  if (lit) {
    const float y = at.y + extent.y + Ui(1.0f);
    looks::Hairline(draw, {at.x, y}, {at.x + extent.x, y}, kOchre, 1.5f);
  }
  looks::Say(draw, GetFonts().text, size, at, lit ? kChalk : kLink, link.text);
  return clicked;
}

std::string_view LinkRow(const std::vector<Link>& links) {
  constexpr float kApart = 26.0f;
  const float wide = WidthLeft();
  float text = 0.0f;
  for (const Link& link : links) {
    text += LinkWidth(link.text);
  }
  const float gaps = static_cast<float>(links.size()) - 1.0f;
  const bool fits = gaps > 0.0f && text + gaps * Ui(kApart) <= wide;
  const float apart = fits ? (wide - text) / gaps : Ui(kApart);
  std::string_view clicked;
  float used = 0.0f;
  for (const Link& link : links) {
    const float extent = LinkWidth(link.text);
    // Half a pixel for the rounding of the gaps.
    if (used > 0.0f && used + apart + extent <= wide + 0.5f) {
      ImGui::SameLine(0.0f, apart);
      used += apart;
    } else {
      used = 0.0f;
    }
    used += extent;
    if (LinkButton(link)) {
      clicked = link.id;
    }
  }
  return clicked;
}

LabelRow BeginRow(const char* label) {
  constexpr float kLead = 122.0f;
  LabelRow row{.at = ImGui::GetCursorScreenPos(),
               .tall = Ui(Tight() ? 36.0f : 42.0f)};
  const float size = Ui(kSmall);
  const float tall =
      GetFonts().text->CalcTextSizeA(size, FLT_MAX, 0.0f, label).y;
  looks::Say(ImGui::GetWindowDrawList(), GetFonts().text, size,
             {row.at.x, row.at.y + (row.tall - tall) / 2.0f}, kLink, label);
  row.room = WidthLeft() - Ui(kLead);
  ImGui::SetCursorScreenPos({row.at.x + Ui(kLead), row.at.y});
  return row;
}

void EndRow(const LabelRow& row) {
  ImGui::SetCursorScreenPos(row.at);
  ImGui::Dummy({WidthLeft(), row.tall});
}

void Stepper(const char* label, const std::vector<std::string>& names,
             uint32_t* at) {
  if (names.size() < 2) {
    return;
  }
  const auto count = static_cast<uint32_t>(names.size());
  *at %= count;
  ImGui::PushID(label);
  const LabelRow row = BeginRow(Tr(label));
  const ImVec2 arrow{Ui(44.0f), row.tall};
  if (Arrow("##back", arrow, -1.0f)) {
    *at = (*at + count - 1) % count;
  }
  TellAbout(Tr(label));
  TellAbout(names[*at]);
  const ImVec2 min = ImGui::GetItemRectMin();
  ImGui::SetCursorScreenPos({min.x + row.room - arrow.x, min.y});
  if (Arrow("##on", arrow, 1.0f)) {
    *at = (*at + 1) % count;
  }
  TellAbout(Tr(label));
  TellAbout(names[*at]);
  looks::WriteMiddle(ImGui::GetWindowDrawList(), GetFonts().text, Ui(18.0f),
                     {min.x + row.room / 2.0f, min.y + row.tall / 2.0f}, kChalk,
                     names[*at]);
  EndRow(row);
  ImGui::PopID();
}

void Swatches(const char* label,
              const google::protobuf::RepeatedField<uint32_t>& palette,
              uint32_t* at, bool by_lightness) {
  if (palette.size() < 2) {
    return;
  }
  *at %= static_cast<uint32_t>(palette.size());
  ImGui::PushID(label);
  std::vector<int> order(palette.size());
  std::iota(order.begin(), order.end(), 0);
  if (by_lightness) {
    const auto lightness = [&](int i) {
      const Color c = GetColor(palette[i]);
      return 0.299f * c.r + 0.587f * c.g + 0.114f * c.b;
    };
    std::ranges::stable_sort(
        order, [&](int a, int b) { return lightness(a) > lightness(b); });
  }
  LabelRow row = BeginRow(Tr(label));
  // Without the label where that would make them too narrow for a finger.
  constexpr float kFinger = 34.0f;
  if (TouchScreen() &&
      row.room < Ui(kFinger) * static_cast<float>(palette.size())) {
    ImGui::SetCursorScreenPos(row.at);
    row.room = WidthLeft();
  }
  const float step = std::min(Ui(TouchScreen() ? 44.0f : 32.0f),
                              row.room / static_cast<float>(palette.size()));
  const ImVec2 from = ImGui::GetCursorScreenPos();
  ImDrawList* draw = ImGui::GetWindowDrawList();
  for (int n = 0; n < palette.size(); ++n) {
    const int i = order[n];
    ImGui::PushID(i);
    ImGui::SetCursorScreenPos({from.x + step * static_cast<float>(n), from.y});
    ImGui::PushStyleColor(ImGuiCol_NavCursor, IM_COL32_BLACK_TRANS);
    if (Control("##swatch", {step, row.tall})) {
      *at = static_cast<uint32_t>(i);
    }
    TellAbout(Tr(label));
    TellAbout(absl::StrCat(n + 1));
    ImGui::PopStyleColor();
    const bool picked = *at == static_cast<uint32_t>(i);
    const ImVec2 middle{from.x + step * (static_cast<float>(n) + 0.5f),
                        from.y + row.tall / 2.0f};
    const Color color = GetColor(palette[i]);
    const float round = std::min(0.36f * step, Ui(11.0f));
    draw->AddCircleFilled(middle, round,
                          IM_COL32(color.r, color.g, color.b, 255));
    if (picked || Pointed()) {
      draw->AddCircle(middle, round + Ui(3.0f), picked ? kOchre : kAsh, 0,
                      Ui(2.0f));
    }
    ImGui::PopID();
  }
  EndRow(row);
  ImGui::PopID();
}

}  // namespace nanommo::form
