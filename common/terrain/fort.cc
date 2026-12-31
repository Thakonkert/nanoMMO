#include "common/terrain/fort.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

namespace nanommo {

namespace {

// Of the solids into the ground, and of the front wall into the rock.
constexpr float kDeep = 3.0f;
constexpr float kIntoRock = 2.0f;
// Of the stairs under the platform, which leaves no gap between them.
constexpr float kLap = 0.05f;
// From the stairs to the way in.
constexpr float kBefore = 0.5f;

}  // namespace

Place TurnedBox::At(float aside, float along) const {
  return {.x = middle.x + along * ahead[0] - aside * ahead[1],
          .z = middle.z + along * ahead[1] + aside * ahead[0]};
}

std::pair<float, float> TurnedBox::From(Place at) const {
  const float dx = at.x - middle.x;
  const float dz = at.z - middle.z;
  return {dz * ahead[0] - dx * ahead[1], dx * ahead[0] + dz * ahead[1]};
}

float TurnedBox::Away(Place at) const {
  const auto [aside, along] = From(at);
  const float wide = std::abs(aside) - half_wide;
  const float deep = std::abs(along) - half_deep;
  const float out_wide = std::max(wide, 0.0f);
  const float out_deep = std::max(deep, 0.0f);
  return std::sqrt(out_wide * out_wide + out_deep * out_deep) +
         std::min(std::max(wide, deep), 0.0f);
}

StoreyPlan PlanOf(const Fort& fort, float floor) {
  StoreyPlan plan;
  const TurnedBox& yard = fort.yard;
  const auto corner = [&yard](float aside, float along) {
    const auto [x, z] = yard.At(aside, along);
    return std::array<float, 2>{x, z};
  };
  const float wide = yard.half_wide;
  const float back = -yard.half_deep;
  const float edge = fort.edge();
  const float foot = fort.foot();
  const float beside = fort.stairs / 2.0f;
  const float top = floor + fort.rise;

  plan.floors.push_back(
      {.hole = true,
       .outline = {corner(-wide, back), corner(wide, back), corner(wide, edge),
                   corner(beside, edge), corner(beside, foot),
                   corner(-beside, foot), corner(-beside, edge),
                   corner(-wide, edge)}});
  const std::array<float, 2> from = corner(0.0f, foot);
  const std::array<float, 2> to = corner(0.0f, edge);
  plan.floors.push_back(
      {.storey = Fort::kStorey,
       .x0 = from[0],
       .z0 = from[1],
       .x1 = to[0],
       .z1 = to[1],
       .rise = Floor::Rise::kAlong,
       .outline = {corner(-beside, foot), corner(beside, foot),
                   corner(beside, edge - kLap), corner(-beside, edge - kLap)},
       .profile = {floor, top}});
  plan.floors.push_back({.storey = Fort::kStorey,
                         .low = top,
                         .high = top,
                         .outline = {corner(-wide, back), corner(wide, back),
                                     corner(wide, edge), corner(-wide, edge)}});

  const auto box = [&](float aside0, float aside1, float along0, float along1,
                       float low, float high, bool carries) {
    const auto [x, z] =
        yard.At((aside0 + aside1) / 2.0f, (along0 + along1) / 2.0f);
    plan.solids.push_back({.x = x,
                           .z = z,
                           .half_x = (aside1 - aside0) / 2.0f,
                           .half_z = (along1 - along0) / 2.0f,
                           .low = low,
                           .high = high,
                           .carries = carries,
                           .along = {-yard.ahead[1], yard.ahead[0]}});
  };
  const float low = floor - kDeep;
  box(-wide, wide, back, edge, low, top, true);
  const float inner = yard.half_deep;
  const float outer = inner + fort.thick;
  const float gate = fort.gate / 2.0f;
  const float tower = gate + fort.tower;
  const float middle = fort.front();
  for (const float side : {-1.0f, 1.0f}) {
    const auto [from_gate, to_rock] =
        std::minmax({side * tower, side * (wide + kIntoRock)});
    box(from_gate, to_rock, inner, outer, low, floor + fort.tall, false);
    const auto [left, right] = std::minmax({side * gate, side * tower});
    box(left, right, middle - fort.tower / 2.0f, middle + fort.tower / 2.0f,
        low, floor + fort.tower_tall, false);
    const auto [aside, along] = fort.Post(side);
    box(aside - Fort::kPost, aside + Fort::kPost, along - Fort::kPost,
        along + Fort::kPost, top, top + Fort::kPostTall, false);
  }
  box(-gate, gate, inner, outer, floor + fort.lintel, floor + fort.tall, false);

  plan.ways_in.push_back(corner(0.0f, foot + kBefore));
  plan.lattice = {
      .x = from[0], .z = from[1], .along = {-yard.ahead[1], yard.ahead[0]}};
  return plan;
}

}  // namespace nanommo
