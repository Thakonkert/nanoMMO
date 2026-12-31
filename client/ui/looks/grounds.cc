#include "client/ui/looks/grounds.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>
#include <span>
#include <utility>
#include <vector>

#include <imgui.h>
#include <imgui_internal.h>

#include "client/ui/looks/carve.h"
#include "client/ui/looks/dark.h"
#include "client/ui/theme.h"
#include "client/ui/ui_state.h"

namespace nanommo::looks {

namespace {

using Inks = std::pair<ImU32, ImU32>;

// Text colors of the window files that aren't in theme.h.
constexpr ImU32 kTitle = IM_COL32(255, 209, 77, 255);
constexpr ImU32 kEnough = IM_COL32(125, 214, 112, 255);
constexpr ImU32 kShort = IM_COL32(143, 122, 112, 255);
constexpr ImU32 kGivingUp = IM_COL32(255, 179, 102, 255);
constexpr ImU32 kEnemy = IM_COL32(255, 79, 69, 255);
constexpr ImU32 kSpeaker = IM_COL32(255, 161, 74, 255);
constexpr ImU32 kServer = IM_COL32(255, 212, 77, 255);
constexpr ImU32 kGuildLine = IM_COL32(115, 230, 115, 255);
constexpr ImU32 kWhisperLine = IM_COL32(255, 128, 204, 255);
constexpr ImU32 kEmoteLine = IM_COL32(158, 158, 158, 255);
constexpr ImU32 kTimeLine = IM_COL32(128, 128, 128, 255);
constexpr ImU32 kLandLine = IM_COL32(255, 242, 196, 255);
constexpr ImU32 kRefusedLine = IM_COL32(255, 115, 97, 255);

constexpr std::array kOnDark = std::to_array<Inks>({
    {colors::kNight, kSoot},
    {colors::kCoal, kSoot},
    {colors::kWine, kPeat},
    {colors::kCrimson, kVermilion},
    {colors::kRed, kVermilion},
    {colors::kEmber, kVermilion},
    {colors::kFlame, kChalk},
    {colors::kGold, kChalk},
    {colors::kGoldLight, kChalk},
    {colors::kGoldDark, kAsh},
    {colors::kBrass, kDust},
    {colors::kPaper, kChalk},
    {colors::kMuted, kAsh},
    {colors::kFaint, kDust},
    {colors::kHealth, kVermilion},
    {colors::kGood, kOchre},
    {colors::kPin, kVermilion},
    {kTitle, kChalk},
    {kEnough, kOchre},
    {kShort, kDust},
    {kGivingUp, kVermilion},
    {kEnemy, kVermilion},
    {kSpeaker, kChalk},
    {kServer, IM_COL32(216, 209, 199, 255)},
    {kGuildLine, IM_COL32(204, 222, 184, 255)},
    {kWhisperLine, IM_COL32(255, 186, 158, 255)},
    {kEmoteLine, IM_COL32(216, 209, 199, 255)},
    {kTimeLine, kDust},
    {kLandLine, kChalk},
    {kRefusedLine, IM_COL32(255, 130, 104, 255)},
    {kRed, kVermilion},
    {kUncut, kDust},
    {kWaiting, IM_COL32(216, 209, 199, 255)},
    {kGreen, kOchre},
});
// Swaps ink and paper on a slab.
constexpr std::array kTurned = std::to_array<Inks>({
    {kInk, kChalk},
    {kBone, kSoot},
    {kSheet, kSoot},
    {kUnder, kPeat},
});
constexpr std::array kKept = std::to_array<Inks>({
    {kInk, kSoot},
    {kBone, kChalk},
    {kSheet, kChalk},
});

ImVec4 Of(ImU32 color, float alpha = 1.0f) {
  ImVec4 out = ImGui::ColorConvertU32ToFloat4(color);
  out.w = alpha;
  return out;
}

}  // namespace

ImU32 InkFor(ImU32 color, Ground ground) {
  const ImU32 solid = color | IM_COL32_A_MASK;
  const auto among = [&](std::span<const Inks> inks) -> std::optional<ImU32> {
    for (const auto& [from, to] : inks) {
      if (from == solid) {
        return (to & ~IM_COL32_A_MASK) | (color & IM_COL32_A_MASK);
      }
    }
    return std::nullopt;
  };
  if (ground == Ground::kPaper) {
    return color;
  }
  const std::optional<ImU32> turned =
      among(ground == Ground::kSlab ? std::span<const Inks>(kTurned)
                                    : std::span<const Inks>(kKept));
  return turned ? *turned : among(kOnDark).value_or(color);
}

AsDrawn::AsDrawn(const ImDrawList* draw)
    : draw_(draw), first_(draw->VtxBuffer.Size) {}

AsDrawn::~AsDrawn() {
  UiState& state = State();
  if (state.as_drawn_frame != ImGui::GetFrameCount()) {
    state.as_drawn_frame = ImGui::GetFrameCount();
    state.as_drawn.clear();
  }
  state.as_drawn.push_back({draw_, first_, draw_->VtxBuffer.Size});
}

void Reink(ImGuiWindow* window, Ground ground) {
  ImU32 last = 0;
  ImU32 ink = 0;
  ImVector<ImDrawVert>& vertices = window->DrawList->VtxBuffer;
  std::vector<std::pair<int, int>> kept;
  for (const AsDrawnRange& range : State().as_drawn) {
    if (range.draw == window->DrawList) {
      kept.emplace_back(range.from, range.to);
    }
  }
  std::size_t next = 0;
  for (int i = 0; i < vertices.Size; ++i) {
    if (next < kept.size() && i >= kept[next].first) {
      i = kept[next++].second - 1;
      continue;
    }
    ImDrawVert& vertex = vertices[i];
    if (vertex.col != last) {
      last = vertex.col;
      ink = Readable(InkFor(last, ground));
    }
    vertex.col = ink;
  }
  for (ImGuiWindow* child : window->DC.ChildWindows) {
    if (child->Active && (child->Flags & ImGuiWindowFlags_Popup) == 0) {
      Reink(child, ground);
    }
  }
}

void Dress(ImGuiStyle& style) {
  constexpr ImU32 kOver = IM_COL32(56, 51, 47, 255);
  ImVec4* c = style.Colors;
  c[ImGuiCol_Text] = Of(kChalk);
  c[ImGuiCol_TextDisabled] = Of(kAsh);
  c[ImGuiCol_WindowBg] = Of(kSoot);
  c[ImGuiCol_ChildBg] = Of(kSoot, 0.0f);
  c[ImGuiCol_PopupBg] = Of(kSoot);
  c[ImGuiCol_Border] = Of(kDust);
  c[ImGuiCol_BorderShadow] = Of(kSoot, 0.0f);
  c[ImGuiCol_FrameBg] = Of(kPeat);
  c[ImGuiCol_FrameBgHovered] = Of(kOver);
  c[ImGuiCol_FrameBgActive] = Of(kOver);
  c[ImGuiCol_ScrollbarBg] = Of(kSoot, 0.0f);
  c[ImGuiCol_ScrollbarGrab] = Of(kAsh, 0.8f);
  c[ImGuiCol_ScrollbarGrabHovered] = Of(kChalk);
  c[ImGuiCol_ScrollbarGrabActive] = Of(kRed);
  c[ImGuiCol_CheckMark] = Of(kChalk);
  c[ImGuiCol_CheckboxSelectedBg] = Of(kDust);
  c[ImGuiCol_SliderGrab] = Of(kChalk);
  c[ImGuiCol_SliderGrabActive] = Of(kRed);
  c[ImGuiCol_Button] = Of(kPeat);
  c[ImGuiCol_ButtonHovered] = Of(kOver);
  c[ImGuiCol_ButtonActive] = Of(kDust);
  c[ImGuiCol_Header] = Of(kDust, 0.65f);
  c[ImGuiCol_HeaderHovered] = Of(kDust, 0.45f);
  c[ImGuiCol_HeaderActive] = Of(kDust);
  c[ImGuiCol_Separator] = Of(kDust);
  c[ImGuiCol_SeparatorHovered] = Of(kChalk);
  c[ImGuiCol_SeparatorActive] = Of(kRed);
  c[ImGuiCol_ResizeGrip] = Of(kDust, 0.0f);
  c[ImGuiCol_ResizeGripHovered] = Of(kChalk, 0.7f);
  c[ImGuiCol_ResizeGripActive] = Of(kRed);
  c[ImGuiCol_InputTextCursor] = Of(kRed);
  c[ImGuiCol_Tab] = Of(kSoot, 0.0f);
  c[ImGuiCol_TabHovered] = Of(kOver);
  c[ImGuiCol_TabSelected] = Of(kDust);
  c[ImGuiCol_TabSelectedOverline] = Of(kDust, 0.0f);
  c[ImGuiCol_TabDimmed] = Of(kSoot, 0.0f);
  c[ImGuiCol_TabDimmedSelected] = Of(kDust);
  c[ImGuiCol_TabDimmedSelectedOverline] = Of(kDust, 0.0f);
  c[ImGuiCol_TableHeaderBg] = Of(kPeat);
  c[ImGuiCol_TableBorderStrong] = Of(kDust);
  c[ImGuiCol_TableBorderLight] = Of(kDust, 0.4f);
  c[ImGuiCol_TableRowBgAlt] = Of(kChalk, 0.06f);
  c[ImGuiCol_TextLink] = Of(kOchre);
  c[ImGuiCol_TextSelectedBg] = Of(kDust, 0.6f);
  c[ImGuiCol_TreeLines] = Of(kDust, 0.6f);
  c[ImGuiCol_DragDropTarget] = Of(kRed);
  c[ImGuiCol_DragDropTargetBg] = Of(kOchre, 0.2f);
  c[ImGuiCol_NavCursor] = Of(kChalk);
  c[ImGuiCol_NavWindowingHighlight] = Of(kRed, 0.7f);
}

}  // namespace nanommo::looks
