#include "client/ui/node_name.h"

#include <cmath>
#include <string>

#include <imgui.h>
#include <raymath.h>
#include "absl/strings/str_cat.h"

#include "client/platform/key_table.h"
#include "client/ui/key_names.h"
#include "client/ui/looks/dark.h"
#include "client/ui/looks/fight.h"
#include "client/ui/looks/hand.h"
#include "client/ui/theme.h"
#include "client/ui/told.h"

namespace nanommo {

namespace {

// Meters.
constexpr float kOver = 0.15f;

constexpr float kNameSize = 17.0f;
constexpr float kNoteSize = 14.0f;
constexpr float kKeySize = 15.0f;

}  // namespace

void DrawNodeName(const NodeName& node, const Camera3D& camera) {
  Vector3 over = node.top;
  over.y += kOver;
  const Vector3 ahead = Vector3Subtract(camera.target, camera.position);
  if (node.shown <= 0.0f ||
      Vector3DotProduct(Vector3Subtract(over, camera.position), ahead) <=
          0.0f) {
    return;
  }
  const Vector2 at = GetWorldToScreen(over, camera);
  ImFont* bold = GetFonts().bold;
  ImFont* plain = GetFonts().text;
  const float size = Ui(kNameSize);
  const float small = Ui(kNoteSize);
  const ImVec2 name = looks::Extent(bold, size, node.name);
  const ImVec2 note =
      node.note.empty() ? ImVec2{} : looks::Extent(plain, small, node.note);
  const std::string key = KeyName(Action::kUse);
  const ImVec2 letter = looks::Extent(bold, Ui(kKeySize), key);
  const float cap = node.key ? letter.x + Ui(15.0f) : 0.0f;
  const float y = std::round(at.y - name.y - note.y);
  float x = std::round(at.x - (cap + name.x) / 2.0f);
  ImDrawList* draw = ImGui::GetBackgroundDrawList();
  const int first = draw->VtxBuffer.Size;
  if (node.key) {
    TellHint(absl::StrCat(key, ", ", node.name));
    looks::DrawKeyCap(draw, {x, y + (name.y - letter.y) / 2.0f}, key, 533);
    x += cap;
  }
  looks::WriteOver(draw, bold, size, {x, y}, looks::kChalk, node.name);
  if (!node.note.empty()) {
    looks::WriteOver(draw, plain, small,
                     {std::round(at.x - note.x / 2.0f), y + name.y},
                     looks::kAsh, node.note);
  }
  looks::FadeSince(draw, first, node.shown);
}

}  // namespace nanommo
