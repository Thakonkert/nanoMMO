#ifndef NANOMMO_CLIENT_UI_UI_STATE_H_
#define NANOMMO_CLIENT_UI_UI_STATE_H_

#include <cstdint>
#include <map>
#include <set>
#include <unordered_map>
#include <vector>

#include <imgui.h>
#include <raylib.h>

#include "client/platform/text_bar.h"
#include "client/platform/text_field.h"
#include "client/ui/looks/grounds.h"
#include "client/ui/looks/palette.h"
#include "client/ui/looks/sight.h"
#include "client/ui/theme.h"
#include "client/ui/told.h"
#include "common/content/items.pb.h"

namespace nanommo {

/// Triangles of a shape cut for an earlier frame, see looks::PrintStamp().
struct Stamp {
  std::vector<ImDrawVert> vertices;
  std::vector<ImDrawIdx> indices;
  /// The frame that drew it last.
  int used = 0;
};

/// Vertices of a draw list that looks::Reink() skips.
struct AsDrawnRange {
  const ImDrawList* draw;
  int from;
  int to;
};

/// Pictures of items, which ItemPreviews makes once the interface asks.
///
/// ```
///   ItemPreviews::Of()  --- missing --> wanted_items, wanted_slots
///                                              |
///   by_item, by_slot   <--- a few a frame --- ItemPreviews::Render()
/// ```
struct ItemPrints {
  std::map<uint32_t, Texture2D> by_item;
  /// The slot's first item, for an empty place.
  std::map<items::Slot, Texture2D> by_slot;
  std::set<uint32_t> wanted_items;
  std::set<items::Slot> wanted_slots;
};

/// What the interface keeps between frames and shares between windows.
///
/// ```
///  ImGui::CreateContext()
///    |
///  State()           makes it at the first call, in ImGuiIO::UserData
///    |
///  ImGui::DestroyContext()    deletes it, by a hook
/// ```
struct UiState {
  Fonts fonts;
  /// Used without the font files.
  Fonts fallback;
  float scale = 1.0f;

  ItemPrints prints;

  /// Of the panels that are open around the current code, the innermost last.
  std::vector<looks::Ground> grounds;

  /// Alpha of idle windows, and the time of the last use of each.
  float faded = 1.0f;
  std::unordered_map<ImGuiID, double> touched;

  /// See looks::SetMoreContrast().
  bool more_contrast = false;
  looks::ColorSet colors = looks::ColorSet::kUsual;

  /// The HUD brightens in a fight. Seconds without one, and the share, [0, 1].
  float quiet_for = 0.0f;
  float stirred = 1.0f;

  int as_drawn_frame = 0;
  std::vector<AsDrawnRange> as_drawn;
  std::unordered_map<uint64_t, Stamp> stamps;

  /// Nameplates fade behind walls.
  looks::Seen seen;
  int seen_frame = 0;

  Telling telling;

  TextFields fields;
  /// Shown on Android alone.
  TextBar bar;
};

/// Of the current ImGui context, which has to exist.
UiState& State();

}  // namespace nanommo

#endif  // NANOMMO_CLIENT_UI_UI_STATE_H_
