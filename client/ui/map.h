#ifndef NANOMMO_CLIENT_UI_MAP_H_
#define NANOMMO_CLIENT_UI_MAP_H_

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <imgui.h>
#include <raylib.h>

#include "client/figures/animator.h"
#include "client/scenery/standards.h"
#include "client/ui/game_menu.h"
#include "client/ui/looks/castle_print.h"
#include "client/ui/looks/chart.h"
#include "client/ui/looks/grounds.h"
#include "common/content/world.pb.h"
#include "common/terrain/lands.h"
#include "common/terrain/terrain.h"

namespace nanommo {

enum class MinimapTurn { kNorthUp, kWithCamera };

/// Projection from the world to the screen. turn is the bearing that points up.
struct MapView {
  Place centre;
  ImVec2 origin;
  float scale = 1.0f;
  float turn = 0.0f;

  ImVec2 Way(float x, float z) const {
    const float c = std::cos(turn);
    const float s = std::sin(turn);
    return {x * c + z * s, -x * s + z * c};
  }

  ImVec2 operator()(float x, float z) const {
    const ImVec2 way = Way((x - centre.x) * scale, (z - centre.z) * scale);
    return {origin.x + way.x, origin.y + way.y};
  }
};

class LandMap {
 public:
  /// Zoom levels, as meters from the player to the edge of the minimap.
  static constexpr std::array<float, 3> kZooms = {25.0f, 45.0f, 80.0f};
  static constexpr float kWidest = 6.0f;

  LandMap() = default;
  ~LandMap();

  LandMap(const LandMap&) = delete;
  LandMap& operator=(const LandMap&) = delete;

  /// Cuts the sheet of a land, beside those of the lands joined to it.
  void Add(const Terrain& terrain, int land, const world::Land& entry);
  bool Has(int land) const;
  void Clear();
  /// Puts the land that the player is in, whose sheet is cut, in the middle.
  void Show(const Terrain& terrain, int land);

  /// Switches between the roofs of a castle and the player's storey.
  void Follow(const Terrain& terrain, const std::vector<Figure>& figures);

  /// radius in points at scale 1. Returns true on a double click.
  bool DrawMinimap(const std::vector<Figure>& figures, uint32_t target,
                   std::optional<Vector3> destination, float heading,
                   MinimapTurn turn, Vector2 top_left, float radius,
                   const std::vector<Banner>& standards = {});

  float minimap_bottom() const { return bottom_; }

  int zoom() const { return zoom_; }

  void set_pin(std::optional<Place> pin) { pin_ = pin; }

  /// Places that the quests in progress ask to visit.
  void set_quests(std::vector<Place> quests) { quests_ = std::move(quests); }

  void set_party(std::vector<looks::Comrade> party) {
    party_ = std::move(party);
  }

  void set_zoom(int zoom);

  struct Marked {
    uint32_t target = 0;
    std::optional<Vector3> destination;
    float heading = 0.0f;
    std::vector<Banner> standards;
  };
  void Mark(Marked marked) { marked_ = std::move(marked); }

  /// Full-size map. Click to walk, drag to pan, wheel to zoom.
  /// wheel in notches, which zoom.
  void BuildPage(const MenuPage& page, const std::vector<Figure>& figures,
                 float wheel);
  std::optional<Place> TakeWalk() { return std::exchange(walk_, std::nullopt); }

  /// True if the map shows a storey, which clicks then refer to.
  bool indoors() const { return level_.has_value(); }

 private:
  struct Sheet {
    /// With the names as the world file has them.
    looks::ChartSite site;
    float half = 0.0f;
    RenderTexture2D print{};
  };

  /// The full map on the screen.
  struct PageFrame {
    ImVec2 min;
    ImVec2 max;
    ImVec2 origin;
    /// From the origin to where the edge of the land may come.
    ImVec2 reach;

    /// Of a land at zoom 1, which fits between the fades.
    float across() const { return 0.85f * (max.y - min.y); }
  };
  static PageFrame FrameOf(const MenuPage& page);

  float ScaleOn(const PageFrame& frame) const {
    return frame.across() * wide_ / (2.0f * half_);
  }
  /// Multiplies the zoom by a factor and keeps the position under at fixed.
  void Zoom(float by, ImVec2 at, const PageFrame& frame);
  void KeepOnLand(const PageFrame& frame);
  /// Takes the drags, the wheel and the clicks on the map.
  void Steer(const PageFrame& frame, const std::vector<Figure>& figures,
             float wheel);
  /// Returns the bottom right corner of the text.
  ImVec2 WritePage(const MenuPage& page, const std::vector<Figure>& figures);
  looks::ChartMarks MarksOf(uint32_t target, std::optional<Vector3> destination,
                            const std::vector<Banner>& standards,
                            bool all) const;

  void ShowCastle(const Terrain& terrain, std::optional<float> level);
  void DropCastles(std::size_t kept);
  void DrawSheets(ImDrawList* draw, const MapView& view, ImVec2 min,
                  ImVec2 max) const;
  /// Fades out at the sides that no other sheet continues.
  void DrawSheet(ImDrawList* draw, const Sheet& sheet,
                 const MapView& view) const;

  std::vector<Sheet> sheets_;
  // LRU cache of castle maps by storey, most recent first.
  std::vector<looks::CastlePrint> castles_;
  std::optional<float> level_;
  std::vector<looks::Comrade> party_;
  Place land_middle_;
  float half_ = 0.0f;
  int land_ = 0;
  int zoom_ = 1;
  float bottom_ = 0.0f;
  float wide_ = 1.0f;
  /// Of the view on the full map.
  Place middle_;
  /// Whether the player dragged or zoomed the map of joined lands, which has
  /// them in the middle until then.
  bool moved_ = false;
  std::optional<Place> pin_;
  std::vector<Place> quests_;
  Marked marked_;
  std::optional<Place> walk_;
  bool dragged_ = false;
};

}  // namespace nanommo

#endif  // NANOMMO_CLIENT_UI_MAP_H_
