#ifndef NANOMMO_CLIENT_RENDER_LAND_SET_H_
#define NANOMMO_CLIENT_RENDER_LAND_SET_H_

#include <cstddef>
#include <cstdint>
#include <memory>
#include <ranges>
#include <vector>

#include <raylib.h>

#include "client/render/land_scene.h"
#include "client/scenery/automatons.h"
#include "client/scenery/falls.h"
#include "client/scenery/territory.h"
#include "client/scenery/weather.h"
#include "common/terrain/terrain.h"

namespace nanommo {

/// The lands that are drawn. They split the plane between them, see Divide(),
/// which gives each place in the world one land.
///
/// ```
///           Meadows   |  Ashlands
///                     |
///      At(-40, 0) *   |   * At(300, 0)
///                     |
///            the border that Divide() puts in the middle
/// ```
class LandSet {
 public:
  bool empty() const { return scenes_.empty(); }
  std::size_t size() const { return scenes_.size(); }

  /// In the order in which they were added, as LandScene&.
  auto all() const {
    return scenes_ |
           std::views::transform(
               [](const std::unique_ptr<LandScene>& scene) -> LandScene& {
                 return *scene;
               });
  }

  bool Has(int land) const;

  /// Adding or removing one divides the plane again, which invalidates what
  /// grounds() returned.
  void Add(std::unique_ptr<LandScene> scene);
  void Remove(int land);
  void Clear();

  /// The land of a place, or null without lands.
  LandScene* At(float x, float z) const;
  const Terrain* TerrainAt(float x, float z) const;
  /// By the distance of their squares from the eye.
  std::vector<LandScene*> Nearest(Vector3 eye) const;

  const Grounds& grounds() const { return grounds_; }
  /// Of the first land since Clear(). The clouds keep their places as lands
  /// come and go.
  uint32_t cloud_seed() const { return cloud_seed_; }

  /// Of all lands together. LandScene::set_first_sight() has where those of a
  /// land start in sights().
  std::vector<Sight> sights() const;
  std::vector<SkyIsland> sky_islands() const;
  std::vector<Weather::Land> weather() const;
  std::vector<Plunge> plunges() const;
  std::vector<Vector3> campfires() const;
  std::vector<Playing> PlayingAt(float seconds) const;

 private:
  void DivideAgain();

  std::vector<std::unique_ptr<LandScene>> scenes_;
  /// Of scenes_, in their order.
  Grounds grounds_;
  uint32_t cloud_seed_ = 0;
};

}  // namespace nanommo

#endif  // NANOMMO_CLIENT_RENDER_LAND_SET_H_
