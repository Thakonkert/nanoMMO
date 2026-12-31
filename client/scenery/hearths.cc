#include "client/scenery/hearths.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

#include <raymath.h>

#include "client/scenery/shapes.h"

namespace nanommo {

namespace {

constexpr Color kSoot = {40, 32, 30, 255};
constexpr Color kIron = {58, 56, 60, 255};
constexpr Color kCharred = {62, 44, 36, 255};
// Lit from within, as a window is.
constexpr Color kEmbers = {255, 128, 48, kLamplit};

class FireplaceBuilder {
 public:
  FireplaceBuilder(const WallSpot& spot, BuiltParts& parts,
                   const PieceSize& size, const HearthLook& look)
      : spot_(spot),
        parts_(parts),
        faces_(parts.inside),
        size_(size),
        look_(look),
        front_(size.deep - 0.1f),
        bed_(look.use == HearthUse::kForge ? 0.62f : 0.07f),
        opening_(size.half - kJamb) {}

  void Build() {
    // The hearthstone and what the fire lies on.
    spot_.Box(faces_, {-size_.half, 0.0f, 0.0f},
              {size_.half, 0.06f, size_.deep}, Shade(look_.stone, 0.85f));
    if (bed_ > 0.1f) {
      Courses(-opening_, opening_, 0.06f, bed_, front_ - 0.03f, 40);
    }
    for (const float hand : {-1.0f, 1.0f}) {
      const float in = hand * opening_;
      const float out = hand * size_.half;
      Courses(std::min(in, out), std::max(in, out), 0.06f, kBeam, front_,
              hand > 0.0f ? 0 : 20);
      // Black on the side of the fire.
      spot_.Box(faces_, {in - 0.012f, bed_, 0.03f},
                {in + 0.012f, kBeam, front_ - 0.04f}, kSoot);
    }
    spot_.Box(faces_, {-opening_, bed_, 0.0f}, {opening_, kBeam, 0.03f}, kSoot);
    spot_.Box(faces_, {-opening_, kBeam - 0.02f, 0.03f},
              {opening_, kBeam, front_ - 0.04f}, kSoot);
    Beam();
    Breast();
    Fire();
    if (look_.use == HearthUse::kCooking) {
      Cauldron();
    }
    Irons();
  }

 private:
  static constexpr float kJamb = 0.25f;
  /// Underside of the beam over the floor.
  static constexpr float kBeam = 0.98f;
  static constexpr float kBeamTall = 0.17f;

  // Stones that end at changing depths, as laid ones do.
  void Courses(float left, float right, float low, float high, float front,
               int die) {
    const int rows =
        std::max(1, static_cast<int>(std::lround((high - low) / 0.19f)));
    const float tall = (high - low) / static_cast<float>(rows);
    const float wide = right - left;
    for (int row = 0; row < rows; ++row) {
      const int index = die + 4 * row;
      const float y = low + tall * static_cast<float>(row);
      const int stones = std::max(
          1,
          static_cast<int>(wide / 0.36f + 0.5f * static_cast<float>(row % 2)));
      const float each = wide / static_cast<float>(stones);
      for (int k = 0; k < stones; ++k) {
        const float x = left + each * static_cast<float>(k);
        const float out = 0.025f * spot_.Dice(index + k, 111);
        spot_.Box(faces_, {x + 0.004f, y, 0.0f},
                  {x + each - 0.004f, y + tall - 0.008f, front - out},
                  Shade(Stone(look_.stone, 7u, die + 8 * row + k), 0.95f));
      }
    }
  }

  void Beam() {
    const float half = size_.half + 0.05f;
    const float top = kBeam + kBeamTall;
    spot_.Box(faces_, {-half, kBeam, 0.0f}, {half, top, front_ + 0.05f},
              Shade(look_.wood, 0.95f));
    spot_.Box(faces_, {-half - 0.03f, top, 0.0f},
              {half + 0.03f, top + 0.035f, size_.deep},
              Shade(look_.wood, 1.2f));
    const float shelf = top + 0.035f;
    const float z = size_.deep - 0.09f;
    AddCandle(spot_.Beside(-0.86f * half, shelf, z, 1), faces_);
    AddCandle(spot_.Beside(0.9f * half, shelf, z, 2), faces_);
    if (look_.use == HearthUse::kWarmth) {
      AddPile(spot_.Beside(0.55f * half, shelf, z, 3), faces_, 3);
      AddMug(spot_.Beside(-0.5f * half, shelf, z, 4), faces_);
    } else {
      AddCrockery(spot_.Beside(-0.45f * half, shelf, z, 5), faces_);
      AddCrockery(spot_.Beside(0.5f * half, shelf, z, 6), faces_);
    }
  }

  // Narrower with each course up to the ceiling.
  void Breast() {
    const float low = kBeam + kBeamTall + 0.03f;
    const float tall = look_.ceiling - low;
    if (tall < 0.1f) {
      return;
    }
    constexpr int kRows = 6;
    const auto ring = [&](int row, float share) {
      const float up = static_cast<float>(row) / kRows;
      const float half =
          std::lerp(size_.half - 0.07f, 0.55f * size_.half, std::sqrt(up)) -
          share;
      const float deep =
          std::lerp(front_ - 0.08f, 0.6f * front_, std::sqrt(up)) - share;
      const float y = low + tall * up;
      return std::vector<Vector3>{
          spot_.At(-half, y, 0.0f), spot_.At(half, y, 0.0f),
          spot_.At(half, y, deep), spot_.At(-half, y, deep)};
    };
    for (int row = 0; row < kRows; ++row) {
      const Color own = Shade(Stone(look_.stone, 11u, row), 1.04f);
      AddSolid(faces_, ring(row, 0.006f * static_cast<float>(row % 2)),
               ring(row + 1, 0.006f * static_cast<float>(row % 2)), own, own);
    }
  }

  void Fire() {
    const float middle = 0.5f * front_ + 0.03f;
    const float reach = 0.62f * opening_;
    spot_.Box(faces_, {-reach, bed_, middle - 0.13f},
              {reach, bed_ + 0.035f, middle + 0.13f}, Shade(kSoot, 1.2f));
    constexpr int kCoals = 9;
    for (int k = 0; k < kCoals; ++k) {
      const float x = reach * (1.8f * spot_.Dice(k, 112) - 0.9f);
      const float z = middle + 0.2f * (spot_.Dice(k, 113) - 0.5f);
      Color own = Shade(kEmbers, 0.7f + 0.4f * spot_.Dice(k, 114));
      own.a = kEmbers.a;
      AddKnob(faces_, spot_.At(x, bed_ + 0.045f, z),
              0.03f + 0.02f * spot_.Dice(k, 115), own);
    }
    if (look_.use != HearthUse::kForge) {
      const std::array<std::array<Vector3, 2>, 3> logs = {{
          {{{-reach, 0.06f, 0.07f}, {0.9f * reach, 0.07f, 0.1f}}},
          {{{-0.9f * reach, 0.07f, -0.08f}, {reach, 0.06f, -0.06f}}},
          {{{-0.55f * reach, 0.14f, -0.1f}, {0.6f * reach, 0.17f, 0.09f}}},
      }};
      constexpr std::array<float, 3> kLog = {0.05f, 0.056f, 0.046f};
      for (const auto& [from, to] : logs) {
        AddTurned(faces_, spot_.At(from.x, bed_ + from.y, middle + from.z),
                  spot_.At(to.x, bed_ + to.y, middle + to.z), kLog, 7,
                  {0.0f, 1.0f, 0.0f}, 1.0f, kCharred);
      }
    }
    const float tall = look_.use == HearthUse::kForge ? 0.3f : 0.55f;
    parts_.flames.push_back({.at = spot_.At(0.0f, bed_ + 0.06f, middle),
                             .tall = tall,
                             .wide = 0.55f * reach});
    parts_.lights.push_back(
        {.at = spot_.At(0.0f, bed_ + 0.35f, size_.deep + 0.35f),
         .reach = 4.6f,
         .strength = 0.9f,
         .indoors = true});
  }

  // It hangs on a chain from the beam.
  void Cauldron() {
    const float z = 0.5f * front_ + 0.05f;
    const WallSpot at = spot_.Beside(0.0f, bed_ + 0.42f, z, 9);
    at.Turned(faces_,
              {{0.07f, 0.0f},
               {0.17f, 0.06f},
               {0.19f, 0.15f},
               {0.15f, 0.23f},
               {0.17f, 0.26f}},
              9, kIron, {92, 78, 52, 255});
    for (const float side : {-1.0f, 1.0f}) {
      AddBar(faces_, at.At(0.15f * side, 0.25f, 0.0f), at.At(0.0f, 0.42f, 0.0f),
             0.009f, kIron);
    }
    AddBar(faces_, at.At(0.0f, 0.42f, 0.0f),
           at.At(0.0f, kBeam - bed_ - 0.42f, 0.0f), 0.012f, kIron);
  }

  // A poker and a shovel against the jamb.
  void Irons() {
    const float x = size_.half - 0.06f;
    for (const float side : {0.0f, 1.0f}) {
      const float at = x - 0.11f * side;
      AddBar(faces_, spot_.At(at, 0.06f, size_.deep - 0.02f),
             spot_.At(at - 0.02f, 0.78f, front_ + 0.015f), 0.011f, kIron);
      if (side > 0.0f) {
        spot_.Box(faces_, {at - 0.05f, 0.06f, size_.deep - 0.035f},
                  {at + 0.05f, 0.2f, size_.deep - 0.02f}, kIron);
      }
    }
  }

  const WallSpot& spot_;
  BuiltParts& parts_;
  std::vector<Face>& faces_;
  const PieceSize& size_;
  const HearthLook& look_;
  float front_;
  float bed_;
  float opening_;
};

}  // namespace

void AddFireplace(const WallSpot& spot, BuiltParts& parts,
                  const PieceSize& size, const HearthLook& look) {
  FireplaceBuilder(spot, parts, size, look).Build();
}

}  // namespace nanommo
