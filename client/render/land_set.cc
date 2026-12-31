#include "client/render/land_set.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <memory>
#include <ranges>
#include <utility>
#include <vector>

namespace nanommo {

bool LandSet::Has(int land) const {
  return std::ranges::contains(all(), land, &LandScene::land);
}

void LandSet::Add(std::unique_ptr<LandScene> scene) {
  if (scenes_.empty()) {
    cloud_seed_ = scene->terrain().seed();
  }
  scenes_.push_back(std::move(scene));
  DivideAgain();
}

void LandSet::Remove(int land) {
  std::erase_if(scenes_, [land](const std::unique_ptr<LandScene>& scene) {
    return scene->land() == land;
  });
  DivideAgain();
}

void LandSet::Clear() {
  // It reads the terrains of the scenes.
  grounds_ = {};
  scenes_.clear();
}

void LandSet::DivideAgain() {
  std::vector<Territory> tiles;
  std::vector<const Terrain*> terrains;
  for (const LandScene& scene : all()) {
    tiles.push_back(SquareOf(scene.terrain()));
    terrains.push_back(&scene.terrain());
  }
  const std::vector<Territory> territories = Divide(tiles);
  const bool aloft = std::ranges::any_of(terrains, [](const Terrain* terrain) {
    return !terrain->shape().sky_islands.empty();
  });
  int lights = 0;
  for (std::size_t k = 0; k < scenes_.size(); ++k) {
    LandScene& scene = *scenes_[k];
    scene.set_territory(territories[k], aloft);
    scene.set_first_sight(lights);
    lights += static_cast<int>(scene.sights().size());
  }
  grounds_ = Grounds(terrains);
}

LandScene* LandSet::At(float x, float z) const {
  const auto found = std::ranges::find_if(
      scenes_, [&](const std::unique_ptr<LandScene>& scene) {
        return scene->territory().Has(x, z);
      });
  if (found != scenes_.end()) {
    return found->get();
  }
  // Past all numbers that Territory has.
  return scenes_.empty() ? nullptr : scenes_.front().get();
}

const Terrain* LandSet::TerrainAt(float x, float z) const {
  const LandScene* scene = At(x, z);
  return scene != nullptr ? &scene->terrain() : nullptr;
}

std::vector<LandScene*> LandSet::Nearest(Vector3 eye) const {
  std::vector<std::pair<float, LandScene*>> lands;
  lands.reserve(scenes_.size());
  for (LandScene& scene : all()) {
    const Territory tile = SquareOf(scene.terrain());
    lands.emplace_back(
        std::hypot(eye.x - std::clamp(eye.x, tile.west, tile.east),
                   eye.z - std::clamp(eye.z, tile.north, tile.south)),
        &scene);
  }
  std::ranges::stable_sort(lands, {}, &std::pair<float, LandScene*>::first);
  std::vector<LandScene*> nearest;
  nearest.reserve(lands.size());
  std::ranges::copy(lands | std::views::values, std::back_inserter(nearest));
  return nearest;
}

std::vector<Sight> LandSet::sights() const {
  std::vector<Sight> sights;
  for (const LandScene& scene : all()) {
    std::ranges::copy(scene.sights(), std::back_inserter(sights));
  }
  return sights;
}

std::vector<SkyIsland> LandSet::sky_islands() const {
  std::vector<SkyIsland> islands;
  for (const LandScene& scene : all()) {
    std::ranges::copy(scene.terrain().shape().sky_islands,
                      std::back_inserter(islands));
  }
  return islands;
}

std::vector<Weather::Land> LandSet::weather() const {
  std::vector<Weather::Land> lands;
  for (const LandScene& scene : all()) {
    lands.push_back({.terrain = &scene.terrain(),
                     .land = scene.land(),
                     .falls = scene.plunges(),
                     .spouts = scene.spouts()});
  }
  return lands;
}

std::vector<Plunge> LandSet::plunges() const {
  std::vector<Plunge> plunges;
  for (const LandScene& scene : all()) {
    std::ranges::copy(scene.plunges(), std::back_inserter(plunges));
  }
  return plunges;
}

std::vector<Vector3> LandSet::campfires() const {
  std::vector<Vector3> campfires;
  for (const LandScene& scene : all()) {
    std::ranges::copy(scene.campfires(), std::back_inserter(campfires));
  }
  return campfires;
}

std::vector<Playing> LandSet::PlayingAt(float seconds) const {
  std::vector<Playing> playing;
  for (const LandScene& scene : all()) {
    scene.Play(seconds, playing);
  }
  return playing;
}

}  // namespace nanommo
