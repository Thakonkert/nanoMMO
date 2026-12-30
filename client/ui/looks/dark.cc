#include "client/ui/looks/dark.h"

#include <algorithm>
#include <array>
#include <cfloat>
#include <cmath>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>

#include <imgui.h>
#include <imgui_internal.h>
#include <raylib.h>
#include <rlgl.h>

#include "client/render/glsl.h"
#include "client/ui/icon.h"
#include "client/ui/looks/carve.h"
#include "client/ui/looks/hand.h"
#include "client/ui/looks/icons.h"
#include "client/ui/theme.h"
#include "client/ui/ui_state.h"

namespace nanommo::looks {

namespace {

// Seconds.
constexpr float kLingers = 4.0f;
constexpr float kRises = 0.25f;
constexpr float kSinks = 1.2f;

struct Smoke {
  ImVec2 min;
  ImVec2 max;
};

// Value noise that tiles, `cells` to a side.
float Noise(float x, float y, int cells) {
  const auto value = [cells](int i, int j) {
    uint32_t hash = static_cast<uint32_t>(i % cells) * 374761393u +
                    static_cast<uint32_t>(j % cells) * 668265263u +
                    static_cast<uint32_t>(cells) * 2246822519u;
    hash = (hash ^ (hash >> 13)) * 1274126177u;
    return static_cast<float>((hash ^ (hash >> 16)) & 0xffffu) / 65535.0f;
  };
  const int i = static_cast<int>(x);
  const int j = static_cast<int>(y);
  float u = x - static_cast<float>(i);
  float v = y - static_cast<float>(j);
  u = u * u * (3.0f - 2.0f * u);
  v = v * v * (3.0f - 2.0f * v);
  return std::lerp(std::lerp(value(i, j), value(i + 1, j), u),
                   std::lerp(value(i, j + 1), value(i + 1, j + 1), u), v);
}

// As smoke.frag reads it, 8 cells to a side in the lowest octave and 32 in
// green.
Texture2D NoiseTexture() {
  constexpr int kSide = 256;
  Image image = GenImageColor(kSide, kSide, BLACK);
  for (int y = 0; y < kSide; ++y) {
    for (int x = 0; x < kSide; ++x) {
      const float u = static_cast<float>(x) / kSide;
      const float v = static_cast<float>(y) / kSide;
      float clouds = 0.0f;
      float share = 0.5f / 0.9375f;
      for (int cells = 8; cells <= 64; cells *= 2) {
        const auto side = static_cast<float>(cells);
        clouds += share * Noise(u * side, v * side, cells);
        share *= 0.5f;
      }
      ImageDrawPixel(
          &image, x, y,
          {static_cast<unsigned char>(255.0f * clouds),
           static_cast<unsigned char>(255.0f * Noise(u * 32, v * 32, 32)), 0,
           255});
    }
  }
  const Texture2D texture = LoadTextureFromImage(image);
  UnloadImage(image);
  SetTextureFilter(texture, TEXTURE_FILTER_BILINEAR);
  SetTextureWrap(texture, TEXTURE_WRAP_REPEAT);
  return texture;
}

// Runs as the frame is drawn, when there is a graphics context.
void BeginSmoke(const ImDrawList* /*list*/, const ImDrawCmd* command) {
  // Kept until the process ends.
  static const Shader shader = LoadGlslFiles(nullptr, "smoke.frag");
  static const Texture2D noise = NoiseTexture();
  static const int noise_place = GetShaderLocation(shader, "noise");
  static const int screen_place = GetShaderLocation(shader, "screen");
  static const int box_place = GetShaderLocation(shader, "box");
  const Smoke& smoke = *static_cast<const Smoke*>(command->UserCallbackData);
  // ImGui works in units of the display, gl_FragCoord in pixels.
  const float point = Ui(1.0f);
  const std::array<float, 2> screen{
      static_cast<float>(GetRenderHeight()),
      point * static_cast<float>(GetRenderWidth()) /
          std::max(1.0f, ImGui::GetIO().DisplaySize.x)};
  const std::array<float, 4> box{smoke.min.x / point, smoke.min.y / point,
                                 (smoke.max.x - smoke.min.x) / point,
                                 (smoke.max.y - smoke.min.y) / point};
  BeginShaderMode(shader);
  SetShaderValue(shader, screen_place, screen.data(), SHADER_UNIFORM_VEC2);
  SetShaderValue(shader, box_place, box.data(), SHADER_UNIFORM_VEC4);
  // GuiRenderer empties the batch after a callback, which would drop a texture
  // set through SetShaderValueTexture.
  constexpr int kSlot = 1;
  SetShaderValue(shader, noise_place, &kSlot, SHADER_UNIFORM_INT);
  rlActiveTextureSlot(kSlot);
  rlEnableTexture(noise.id);
  rlActiveTextureSlot(0);
}

void EndSmoke(const ImDrawList* /*list*/, const ImDrawCmd* /*command*/) {
  rlDrawRenderBatchActive();
  rlActiveTextureSlot(1);
  rlDisableTexture();
  rlActiveTextureSlot(0);
  EndShaderMode();
}

ImU32 Shade(ImU32 color, float share) {
  const float alpha =
      static_cast<float>((color >> IM_COL32_A_SHIFT) & 0xFFu) / 255.0f;
  return Faded(kSoot, share * alpha);
}

}  // namespace

void Hairline(ImDrawList* draw, ImVec2 from, ImVec2 to, ImU32 color,
              float wide) {
  const float thick = std::max(1.0f, std::round(Ui(wide)));
  if (from.y == to.y) {
    const float y = std::round(from.y);
    draw->AddRectFilled({from.x, y}, {to.x, y + thick}, color);
  } else if (from.x == to.x) {
    const float x = std::round(from.x);
    draw->AddRectFilled({x, from.y}, {x + thick, to.y}, color);
  } else {
    draw->AddLine(from, to, color, thick);
  }
}

void Level(ImDrawList* draw, ImVec2 min, ImVec2 max, float share, ImU32 color,
           bool shaded) {
  min = {std::round(min.x), std::round(min.y)};
  max = {std::round(max.x), std::max(std::round(max.y), min.y + 1.0f)};
  if (shaded) {
    const float out = std::max(1.0f, std::round(Ui(1.5f)));
    draw->AddRectFilled({min.x - out, min.y - out}, {max.x + out, max.y + out},
                        Shade(color, 0.5f));
  }
  draw->AddRectFilled(
      min, max,
      Faded(kChalk, 0.24f * static_cast<float>((color >> 24) & 0xFFu) / 255.f));
  const float full =
      std::round((max.x - min.x) * std::clamp(share, 0.0f, 1.0f));
  if (full >= 1.0f) {
    draw->AddRectFilled(min, {min.x + full, max.y}, color);
  }
}

void WriteOver(ImDrawList* draw, ImFont* font, float size, ImVec2 at,
               ImU32 color, const std::string& text) {
  constexpr std::array<std::pair<float, float>, 2> kRings = {
      {{1.2f, 0.5f}, {3.0f, 0.17f}}};
  constexpr int kAround = 8;
  const float grown = std::clamp(size / Ui(20.0f), 1.0f, 1.8f);
  for (const auto& [reach, dark] : kRings) {
    const ImU32 shade = Shade(color, dark);
    for (int i = 0; i < kAround; ++i) {
      const float turn = 6.2831853f * (static_cast<float>(i) + 0.5f) /
                         static_cast<float>(kAround);
      const float r = Ui(reach) * grown;
      draw->AddText(font, std::round(size),
                    {std::floor(at.x) + r * std::cos(turn),
                     std::floor(at.y) + r * std::sin(turn) + Ui(0.8f)},
                    shade, text.c_str());
    }
  }
  Write(draw, font, size, at, color, text);
}

void CutOver(ImDrawList* draw, std::string_view icon, ImVec2 centre, float size,
             ImU32 color, ImU32 other) {
  const auto whole = [](float at) { return std::round(at); };
  centre = {whole(centre.x), whole(centre.y)};
  for (const auto& [reach, dark] :
       {std::pair{3.4f, 0.16f}, std::pair{1.6f, 0.42f}}) {
    const ImU32 shade = Shade(color, dark);
    Stamped(draw, centre, StampKey(icon, 61, shade, size, reach),
            [&](ImVec2 at) {
              DrawSilhouette(draw, IconNamed(icon), at, size, shade, Ui(reach));
            });
  }
  Stamped(draw, centre, StampKey(icon, 62, color, size), [&](ImVec2 at) {
    DrawIcon(draw, IconNamed(icon), at, size,
             {.body = color, .other = other, .cut = kSoot});
  });
}

void GlyphOver(ImDrawList* draw, uint32_t code, ImVec2 centre, float size,
               ImU32 color) {
  ImFont* font = GetFonts().text;
  const std::string text = nanommo::Icon(code);
  constexpr float kMeasured = 32.0f;
  ImFontGlyph* glyph =
      font->GetFontBaked(kMeasured)->FindGlyph(static_cast<ImWchar>(code));
  if (glyph == nullptr) {
    return;
  }
  const float most =
      std::max({glyph->X1 - glyph->X0, glyph->Y1 - glyph->Y0, 1.0f});
  const float grown = std::round(kMeasured * 0.94f * size / most);
  const float share = grown / kMeasured;
  WriteOver(draw, font, grown,
            {centre.x - share * (glyph->X0 + glyph->X1) / 2.0f,
             centre.y - share * (glyph->Y0 + glyph->Y1) / 2.0f},
            color, text);
}

void Dusk(ImVec2 min, ImVec2 max, float strength) {
  if (max.x <= min.x || max.y <= min.y) {
    return;
  }
  ImDrawList* draw = ImGui::GetBackgroundDrawList();
  const float out = Ui(24.0f);
  Smoke smoke{.min = {min.x - out, min.y - out},
              .max = {max.x + out, max.y + out}};
  draw->AddCallback(BeginSmoke, &smoke, sizeof(smoke));
  draw->AddRectFilled(smoke.min, smoke.max, Faded(IM_COL32_WHITE, strength));
  draw->AddCallback(EndSmoke);
}

void FadeSince(ImDrawList* draw, int vertex, float alpha) {
  for (int i = vertex; i < draw->VtxBuffer.Size; ++i) {
    draw->VtxBuffer[i].col = Faded(draw->VtxBuffer[i].col, alpha);
  }
}

float Say(ImDrawList* draw, ImFont* font, float size, ImVec2 at, ImU32 color,
          const std::string& text, float wrap) {
  size = std::round(size);
  draw->AddText(font, size, {std::floor(at.x), std::floor(at.y)}, color,
                text.c_str(), nullptr, wrap);
  return font->CalcTextSizeA(size, FLT_MAX, wrap, text.c_str()).y;
}

void SayRight(ImDrawList* draw, ImFont* font, float size, ImVec2 top_right,
              ImU32 color, const std::string& text) {
  const ImVec2 extent = Extent(font, size, text);
  Say(draw, font, size, {top_right.x - extent.x, top_right.y}, color, text);
}

PageRow Row(const char* id, ImVec2 at, ImVec2 size, bool picked) {
  ImGui::SetCursorScreenPos(at);
  PageRow row;
  row.clicked = ImGui::InvisibleButton(id, size);
  row.hovered = ImGui::IsItemHovered();
  if (row.hovered) {
    ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
  }
  if (picked) {
    DrawNick(ImGui::GetWindowDrawList(),
             {at.x - Ui(20.0f), at.y + size.y / 2.0f},
             std::min(size.y * 0.8f, Ui(44.0f)));
  }
  return row;
}

void DrawNick(ImDrawList* draw, ImVec2 left_middle, float tall) {
  const float half = tall / 2.0f;
  Stamped(draw, left_middle, StampKey("nick", 830, kOchre, tall),
          [&](ImVec2 at) {
            Fill(draw,
                 {{at.x + Ui(1.5f), at.y - half},
                  {at.x + Ui(6.5f), at.y - half * 0.72f},
                  {at.x + Ui(4.5f), at.y + half * 0.2f},
                  {at.x + Ui(1.0f), at.y + half}},
                 kOchre);
          });
}

void DrawTabCut(ImDrawList* draw, ImVec2 left, float wide, float share,
                uint32_t seed) {
  Path line;
  constexpr int kPoints = 12;
  for (int i = 0; i <= kPoints; ++i) {
    const float s = static_cast<float>(i) / kPoints;
    line.push_back({left.x + wide * share * s,
                    left.y + Ui(1.1f) * Drift(s * 5.0f, seed) - Ui(1.5f) * s});
  }
  Stroke(
      draw, line,
      [](float s) { return Ui(2.9f) * std::pow(1.0f - s, 0.45f) + Ui(0.4f); },
      kOchre);
}

float Trailing(const char* id, float share) {
  // Delay in seconds, and fall rate in shares per second.
  constexpr float kWaits = 0.35f;
  constexpr float kFalls = 0.9f;
  ImGuiStorage* kept = ImGui::GetStateStorage();
  const ImGuiID behind_id = ImGui::GetID(id);
  ImGui::PushID(id);
  const ImGuiID waited_id = ImGui::GetID("waited");
  const ImGuiID last_id = ImGui::GetID("last");
  ImGui::PopID();
  const float seconds = std::min(ImGui::GetIO().DeltaTime, 0.1f);
  // By value, since an insertion moves what GetFloatRef() points to.
  float behind = kept->GetFloat(behind_id, share);
  const float waited = share < kept->GetFloat(last_id, share)
                           ? 0.0f
                           : kept->GetFloat(waited_id) + seconds;
  if (share >= behind) {
    behind = share;
  } else if (waited > kWaits) {
    behind = std::max(share, behind - kFalls * seconds);
  }
  kept->SetFloat(behind_id, behind);
  kept->SetFloat(waited_id, waited);
  kept->SetFloat(last_id, share);
  return behind;
}

void Stir(bool busy, float seconds) {
  UiState& state = State();
  state.quiet_for = busy ? 0.0f : state.quiet_for + seconds;
  state.stirred = std::clamp(
      state.stirred +
          (state.quiet_for < kLingers ? seconds / kRises : -seconds / kSinks),
      0.0f, 1.0f);
}

float Stirred() {
  const float stirred = State().stirred;
  return stirred * stirred * (3.0f - 2.0f * stirred);
}

namespace {

// Half of the width, and the height of the area around an arrow, in points.
constexpr float kArrowReach = 34.0f;
constexpr float kArrowTall = 24.0f;

// Scrolls toward a place that a click on an arrow has set. -1 is up.
class Scroller {
 public:
  Scroller()
      : kept_(ImGui::GetStateStorage()),
        goal_id_(ImGui::GetID("##scroll goal")),
        goal_(kept_->GetFloat(goal_id_, kNone)) {}

  // Whether the pointer is over the arrow.
  bool Take(ImVec2 tip, float way) {
    const float reach = Ui(kArrowReach);
    const float tall = Ui(kArrowTall);
    const ImVec2 min{tip.x - reach, way < 0.0f ? tip.y : tip.y - tall};
    const ImVec2 max{tip.x + reach, min.y + tall};
    const ImGuiID id =
        ImGui::GetID(way < 0.0f ? "##scroll up" : "##scroll down");
    const bool over = ImGui::IsWindowHovered(
                          ImGuiHoveredFlags_AllowWhenBlockedByActiveItem) &&
                      ImGui::IsMouseHoveringRect(min, max);
    if (over && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
      // Takes the click from what is scrolled under the arrow.
      ImGui::SetActiveID(id, ImGui::GetCurrentWindow());
      goal_ = ImGui::GetScrollY() + way * kPage * ImGui::GetWindowHeight();
    }
    if (ImGui::GetActiveID() == id) {
      ImGui::KeepAliveID(id);
      if (!ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
        ImGui::ClearActiveID();
      } else if (ImGui::GetIO().MouseDownDuration[0] > kHeld) {
        goal_ = ImGui::GetScrollY() + way * kPage * ImGui::GetWindowHeight();
      }
    }
    return over;
  }

  void Scroll() {
    const ImGuiIO& io = ImGui::GetIO();
    if (goal_ == kNone) {
      return;
    }
    goal_ = std::clamp(goal_, 0.0f, ImGui::GetScrollMaxY());
    const float left = goal_ - ImGui::GetScrollY();
    if (std::abs(left) < 1.0f || io.MouseWheel != 0.0f) {
      goal_ = kNone;
    } else {
      const float by = left * (1.0f - std::exp(-kPull * io.DeltaTime));
      ImGui::SetScrollY(ImGui::GetScrollY() +
                        std::copysign(std::max(std::abs(by), 1.0f), left));
    }
    kept_->SetFloat(goal_id_, goal_);
  }

 private:
  static constexpr float kNone = -1e9f;
  // Of the height of the window.
  static constexpr float kPage = 0.8f;
  // Seconds.
  static constexpr float kHeld = 0.3f;
  // Per second.
  static constexpr float kPull = 14.0f;

  ImGuiStorage* kept_;
  ImGuiID goal_id_;
  float goal_;
};

}  // namespace

void ShowMore() {
  ImDrawList* draw = ImGui::GetWindowDrawList();
  const ImVec2 min = ImGui::GetWindowPos();
  const ImVec2 size = ImGui::GetWindowSize();
  const float reach = ImGui::GetTextLineHeight() * 1.4f;
  // The arrow's height, which the text is fully clear of.
  const float clear = Ui(11.0f);
  const bool above = ImGui::GetScrollY() > 1.0f;
  const bool below = ImGui::GetScrollY() < ImGui::GetScrollMaxY() - 1.0f;
  Scroller scroller;
  const ImVec2 up{min.x + size.x / 2.0f, min.y};
  const ImVec2 down{up.x, min.y + size.y};
  const bool over_up = above && scroller.Take(up, -1.0f);
  const bool over_down = below && scroller.Take(down, 1.0f);
  scroller.Scroll();
  if (!above && !below) {
    return;
  }
  if (over_up || over_down) {
    ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
  }
  const float bottom = min.y + size.y;
  for (ImDrawVert& vertex : draw->VtxBuffer) {
    const float top_share =
        above ? (vertex.pos.y - min.y - clear) / reach : 1.0f;
    const float low_share =
        below ? (bottom - vertex.pos.y - clear) / reach : 1.0f;
    if (const float share = std::min(top_share, low_share); share < 1.0f) {
      vertex.col = Faded(vertex.col, std::max(share, 0.0f));
    }
  }
  const auto arrow = [&](float y, float way, bool over) {
    const ImVec2 tip{min.x + size.x / 2.0f, y};
    const float wide = Ui(over ? 11.0f : 8.0f);
    const float tall = Ui(over ? 7.0f : 5.0f);
    const Path line{{tip.x - wide, tip.y - way * tall},
                    tip,
                    {tip.x + wide, tip.y - way * tall}};
    Stroke(draw, line, Even(Ui(over ? 6.0f : 5.0f)), Faded(kSoot, 0.8f));
    Stroke(draw, line, Even(Ui(over ? 3.2f : 2.4f)), kChalk);
  };
  if (above) {
    arrow(min.y + Ui(3.0f), -1.0f, over_up);
  }
  if (below) {
    arrow(bottom - Ui(3.0f), 1.0f, over_down);
  }
}

}  // namespace nanommo::looks
