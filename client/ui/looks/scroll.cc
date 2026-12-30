#include "client/ui/looks/scroll.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>

#include <imgui.h>
#include <raymath.h>

#include "client/ui/looks/carve.h"
#include "client/ui/looks/hand.h"
#include "client/ui/theme.h"

namespace nanommo::looks {

namespace {

// In pixels at a size of 1.
constexpr float kHalf = 17.0f;
constexpr float kRoll = 5.6f;
constexpr float kLow = kRoll;
constexpr float kHigh = kScrollTall - kRoll;
/// Half the length of a roll, and where its knobs are.
constexpr float kLong = kHalf + 2.6f;
constexpr float kKnobAt = kLong + 3.4f;
constexpr float kKnob = 3.2f;
constexpr float kLetter = 66.0f;
constexpr float kRim = 2.4f;

// Seen from a little above, as the crystal over a target is.
constexpr float kTilt = 0.22f;
constexpr float kSways = 0.5f;
constexpr float kSpeed = 0.9f;

constexpr ImU32 kShade = IM_COL32(168, 126, 74, 255);
constexpr ImU32 kPaper = IM_COL32(248, 232, 190, 255);
constexpr ImU32 kGiltShade = IM_COL32(146, 88, 30, 255);
constexpr ImU32 kSignInk = IM_COL32(172, 34, 22, 255);

constexpr int kRows = 7;
constexpr int kStrips = 7;

/// A turn about the height, and the way to the screen.
class Turned3 {
 public:
  Turned3(ImVec2 foot, float size, float turn)
      : foot_(foot), size_(size), cos_(std::cos(turn)), sin_(std::sin(turn)) {}

  /// z is toward the viewer.
  ImVec2 operator()(float x, float y, float z) const {
    const float near = z * cos_ - x * sin_;
    return {foot_.x + size_ * (x * cos_ + z * sin_),
            foot_.y - size_ * (y - kTilt * near)};
  }

  /// The side whose end faces the viewer, 1 or -1.
  float open() const { return sin_ < 0.0f ? 1.0f : -1.0f; }

 private:
  ImVec2 foot_;
  float size_;
  float cos_;
  float sin_;
};

// By the share of the height of the sheet.
float Bulge(float share) { return 1.0f + 4.0f * std::sin(PI * share); }

ImU32 Lit(float share, float shown) {
  return Faded(Mixed(kShade, kPaper, std::clamp(share, 0.0f, 1.0f)), shown);
}

// Without soft edges, which show as seams between neighbors.
void Flat(ImDrawList* draw, const std::array<ImVec2, 4>& corners, ImU32 color) {
  const ImVec2 white = ImGui::GetFontTexUvWhitePixel();
  draw->PrimReserve(6, 4);
  draw->PrimQuadUV(corners[0], corners[1], corners[2], corners[3], white, white,
                   white, white, color);
}

Path SheetOf(const Turned3& on) {
  Path path;
  const auto edge = [&](int row, float side) {
    const float share = static_cast<float>(row) / kRows;
    const float torn =
        1.6f * (Chance(static_cast<uint32_t>(row) * 2u + (side > 0.0f)) - 0.6f);
    return on(side * (kHalf + torn), std::lerp(kHigh, kLow, share),
              Bulge(share));
  };
  for (int row = 0; row <= kRows; ++row) {
    path.push_back(edge(row, 1.0f));
  }
  for (int row = kRows; row >= 0; --row) {
    path.push_back(edge(row, -1.0f));
  }
  return path;
}

// Points on a roll, by the angle over the direction to the viewer.
ImVec2 OnRoll(const Turned3& on, float x, float y, float angle) {
  return on(x, y + kRoll * std::sin(angle), kRoll * std::cos(angle));
}

Path RollOf(const Turned3& on, float y) {
  return {OnRoll(on, -kLong, y, 0.5f * PI),  OnRoll(on, kLong, y, 0.5f * PI),
          OnRoll(on, kLong, y, 0.0f),        OnRoll(on, kLong, y, -0.5f * PI),
          OnRoll(on, -kLong, y, -0.5f * PI), OnRoll(on, -kLong, y, 0.0f)};
}

void DrawRoll(ImDrawList* draw, const Turned3& on, float y, float shown) {
  Fill(draw, RollOf(on, y), Lit(0.5f, shown));
  for (int k = 0; k < kStrips; ++k) {
    const auto angle = [](int step) {
      return PI * (0.5f - static_cast<float>(step) / kStrips);
    };
    const float middle = 0.5f * (angle(k) + angle(k + 1));
    // The light comes from above.
    const float lit = 0.5f + 0.62f * std::sin(middle + 0.35f);
    Flat(draw,
         {OnRoll(on, -kLong, y, angle(k)), OnRoll(on, kLong, y, angle(k)),
          OnRoll(on, kLong, y, angle(k + 1)),
          OnRoll(on, -kLong, y, angle(k + 1))},
         Lit(lit, shown));
  }
  // The end of the roll, with a turn of the sheet in it.
  const float side = on.open() * kLong;
  const auto ring = [&](float radius) {
    Path path;
    for (int k = 0; k < 14; ++k) {
      const float angle = 2.0f * PI * static_cast<float>(k) / 14.0f;
      path.push_back(on(side, y + radius * std::sin(angle),
                        -on.open() * radius * std::cos(angle)));
    }
    return path;
  };
  Fill(draw, Clockwise(ring(kRoll)), Lit(0.18f, shown));
  Fill(draw, Clockwise(ring(0.6f * kRoll)), Lit(0.6f, shown));
}

void DrawKnob(ImDrawList* draw, const Turned3& on, float side, float y,
              float size, float shown) {
  const ImVec2 at = on(side * kKnobAt, y, 0.0f);
  const float radius = size * kKnob;
  draw->AddCircleFilled(at, radius + Ui(kRim) * 0.8f, Faded(kInk, shown));
  draw->AddCircleFilled(at, radius, Faded(kGiltShade, shown));
  draw->AddCircleFilled({at.x - 0.2f * radius, at.y - 0.22f * radius},
                        0.72f * radius, Faded(kOchre, shown));
  draw->AddCircleFilled({at.x - 0.34f * radius, at.y - 0.38f * radius},
                        0.26f * radius, Faded(kBone, shown));
}

void DrawSheet(ImDrawList* draw, const Turned3& on, float shown) {
  const Path sheet = SheetOf(on);
  Fill(draw, sheet, Lit(0.75f, shown));
  for (int row = 0; row < kRows; ++row) {
    const auto last = static_cast<int>(sheet.size()) - 1;
    const float share = (static_cast<float>(row) + 0.5f) / kRows;
    // In the shade of the upper roll, and darker again where it turns under.
    const float lit =
        1.0f - 0.55f * std::exp(-7.0f * share) - 0.4f * std::pow(share, 5.0f);
    Flat(draw,
         {sheet[last - row], sheet[row], sheet[row + 1], sheet[last - row - 1]},
         Lit(lit, shown));
  }
  // Age, along both sides.
  for (const float side : {-1.0f, 1.0f}) {
    Path stain;
    for (int row = 0; row <= kRows; ++row) {
      const float share = static_cast<float>(row) / kRows;
      stain.push_back(on(side * (kHalf - 1.4f), std::lerp(kHigh, kLow, share),
                         Bulge(share)));
    }
    Stroke(draw, stain, Swelling(Ui(2.6f)), Faded(kShade, 0.4f * shown));
  }
}

// Bends the letter along with the sheet.
void DrawSign(ImDrawList* draw, const Turned3& on, ImVec2 foot, float size,
              char sign, float shown) {
  const std::string text(1, sign);
  ImFont* font = GetFonts().title;
  const float tall = size * kLetter;
  const ImVec2 extent = Extent(font, tall, text);
  const float middle = foot.y - size * 0.5f * kScrollTall;
  const int first = draw->VtxBuffer.Size;
  Write(draw, font, tall, {foot.x - extent.x / 2.0f, middle - 0.52f * extent.y},
        Faded(kSignInk, shown), text);
  for (int k = first; k < draw->VtxBuffer.Size; ++k) {
    ImVec2& at = draw->VtxBuffer[k].pos;
    const float x = (at.x - foot.x) / size;
    const float y = (foot.y - at.y) / size;
    at = on(x, y, Bulge(std::clamp((kHigh - y) / (kHigh - kLow), 0.0f, 1.0f)));
  }
}

}  // namespace

void DrawScroll(ImDrawList* draw, ImVec2 foot, float size, char sign,
                float seconds, float shown) {
  const Turned3 on(foot, size, kSways * std::sin(kSpeed * seconds));
  for (const Path& path : {SheetOf(on), RollOf(on, kLow), RollOf(on, kHigh)}) {
    draw->AddPolyline(path.data(), static_cast<int>(path.size()),
                      Faded(kInk, shown), Ui(2.0f * kRim), ImDrawFlags_Closed);
  }
  for (const float y : {kLow, kHigh}) {
    DrawKnob(draw, on, -on.open(), y, size, shown);
  }
  DrawSheet(draw, on, shown);
  DrawSign(draw, on, foot, size, sign, shown);
  for (const float y : {kLow, kHigh}) {
    DrawRoll(draw, on, y, shown);
    DrawKnob(draw, on, on.open(), y, size, shown);
  }
}

}  // namespace nanommo::looks
