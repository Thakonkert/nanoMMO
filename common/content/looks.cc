#include "common/content/looks.h"

#include <algorithm>

#include "common/content/figures.h"

namespace nanommo {

namespace {

// Entries of a list that ids pick from, where a `limit` of 0 stands for all.
uint32_t PickedFrom(int size, uint32_t limit) {
  const auto all = static_cast<uint32_t>(std::max(size, 1));
  return limit > 0 ? std::min(limit, all) : all;
}

}  // namespace

protocol::Looks DerivedLooks(const figures::Figures& figures,
                             const rig::Rig& rig, uint32_t id) {
  // Multiplicative hash, which spreads consecutive ids.
  const uint32_t mixed = id * 2654435761u;
  protocol::Looks looks;
  looks.set_build(id % PickedFrom(rig.builds_size(), rig.builds_by_id()));
  looks.set_skin((mixed >> 8) %
                 PickedFrom(figures.skins_size(), figures.skins_by_id()));
  looks.set_hair_color((mixed >> 16) %
                       PickedFrom(figures.hair_colors_size(), 0));
  looks.set_hair((mixed >> 24) % PickedFrom(figures.hairs_size(), 0));
  const FacePick face = FaceOf(figures, {}, id);
  looks.set_eyes(static_cast<uint32_t>(face.eyes));
  looks.set_eye_lines(static_cast<uint32_t>(face.lines));
  looks.set_mouth(static_cast<uint32_t>(face.mouth));
  return looks;
}

protocol::Looks LooksOf(const figures::Preset& preset) {
  protocol::Looks looks;
  looks.set_build(preset.build());
  looks.set_skin(preset.skin());
  looks.set_hair_color(preset.hair_color());
  looks.set_hair(preset.hair());
  looks.set_eyes(preset.eyes());
  looks.set_eye_lines(preset.eye_lines());
  looks.set_mouth(preset.mouth());
  return looks;
}

}  // namespace nanommo
