#include "common/content/furniture.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>
#include <span>
#include <utility>
#include <vector>

#include "common/terrain/storeys.h"

namespace nanommo {

namespace {

using Kind = Furniture::Kind;
using Wall = Furniture::Wall;

// From a wall to the back of a piece.
constexpr float kGap = 0.02f;

/// Walls by the side that the door is on.
enum class Side : uint8_t { kBack, kFar, kNear };

/// A piece before the size of the room is known.
struct Piece {
  Kind kind = Kind::kShelf;
  Side side = Side::kBack;
  /// From -1 to 1, along the back wall from the far corner to the near one and
  /// along the others from the back to the front.
  float along = 0.0f;
  float wide = 1.0f;
  float deep = 0.3f;
  float high = 0.8f;
};

constexpr Piece Shelf(Side side, float along, float wide) {
  return {Kind::kShelf, side, along, wide, 0.32f, 1.95f};
}
constexpr Piece Table(Side side, float along, float wide) {
  return {Kind::kTable, side, along, wide, 0.9f, 0.76f};
}
constexpr Piece Counter(Side side, float along, float wide) {
  return {Kind::kCounter, side, along, wide, 0.55f, 0.95f};
}
constexpr Piece Rack(Side side, float along, float wide) {
  return {Kind::kRack, side, along, wide, 0.3f, 1.75f};
}
constexpr Piece Chest(Side side, float along) {
  return {Kind::kChest, side, along, 0.85f, 0.5f, 0.55f};
}
constexpr Piece Barrel(Side side, float along) {
  return {Kind::kBarrel, side, along, 0.56f, 0.56f, 0.8f};
}
constexpr Piece Sack(Side side, float along) {
  return {Kind::kSack, side, along, 0.5f, 0.5f, 0.5f};
}
constexpr Piece Bed() {
  return {Kind::kBed, Side::kFar, -1.0f, 1.85f, 0.95f, 0.5f};
}
constexpr Piece Rug(float wide, float deep) {
  return {Kind::kRug, Side::kBack, 0.0f, wide, deep, 0.0f};
}

// In the order of their claim to the floor.
constexpr Piece kBookshop[] = {
    Rug(2.0f, 1.4f),
    Shelf(Side::kBack, -1.0f, 1.65f),
    Shelf(Side::kBack, 1.0f, 1.65f),
    Shelf(Side::kFar, -1.0f, 1.35f),
    Shelf(Side::kNear, -1.0f, 1.2f),
    Table(Side::kFar, 1.0f, 1.3f),
};
constexpr Piece kArmory[] = {
    Rug(2.0f, 1.3f),
    Rack(Side::kBack, -1.0f, 1.6f),
    Rack(Side::kBack, 1.0f, 1.6f),
    Chest(Side::kNear, -1.0f),
    Counter(Side::kFar, 1.0f, 1.7f),
    Barrel(Side::kFar, -1.0f),
};
constexpr Piece kApothecary[] = {
    Shelf(Side::kBack, -1.0f, 1.45f), Shelf(Side::kBack, 1.0f, 1.45f),
    Counter(Side::kFar, 1.0f, 1.5f),  Barrel(Side::kNear, -1.0f),
    Shelf(Side::kFar, -1.0f, 1.0f),
};
constexpr Piece kInn[] = {
    Counter(Side::kBack, 0.0f, 2.6f), Barrel(Side::kBack, -1.0f),
    Barrel(Side::kBack, 1.0f),        Table(Side::kFar, 1.0f, 1.3f),
    Table(Side::kFar, -1.0f, 1.3f),   Table(Side::kNear, -1.0f, 1.2f),
    Barrel(Side::kBack, -0.72f),
};
constexpr Piece kStore[] = {
    Shelf(Side::kBack, -1.0f, 1.65f), Shelf(Side::kBack, 1.0f, 1.65f),
    Counter(Side::kFar, 1.0f, 1.6f),  Sack(Side::kNear, -1.0f),
    Barrel(Side::kFar, -1.0f),        Sack(Side::kFar, -0.3f),
    Sack(Side::kNear, -0.5f),
};
constexpr Piece kBakery[] = {
    Shelf(Side::kBack, -1.0f, 1.55f), Shelf(Side::kBack, 1.0f, 1.55f),
    Counter(Side::kFar, 1.0f, 1.6f),  Sack(Side::kFar, -1.0f),
    Sack(Side::kNear, -1.0f),         Barrel(Side::kFar, -0.4f),
};
constexpr Piece kFishmonger[] = {
    Counter(Side::kFar, 1.0f, 1.8f), Barrel(Side::kBack, -1.0f),
    Barrel(Side::kBack, -0.55f),     Shelf(Side::kBack, 1.0f, 1.4f),
    Barrel(Side::kNear, -1.0f),
};
constexpr Piece kCobbler[] = {
    Shelf(Side::kBack, -1.0f, 1.35f),
    Shelf(Side::kBack, 1.0f, 1.35f),
    Table(Side::kFar, 1.0f, 1.2f),
    Chest(Side::kFar, -1.0f),
};
constexpr Piece kSmithy[] = {
    {Kind::kAnvil, Side::kFar, 0.35f, 0.75f, 0.5f, 0.85f},
    Rack(Side::kBack, -1.0f, 1.5f),
    Chest(Side::kBack, 1.0f),
    Barrel(Side::kNear, -1.0f),
    Barrel(Side::kFar, -1.0f),
};
constexpr Piece kBedroom[] = {
    Rug(1.6f, 1.2f),
    Bed(),
    Chest(Side::kBack, 1.0f),
    Shelf(Side::kNear, -1.0f, 0.95f),
    Table(Side::kFar, 1.0f, 0.95f),
};
constexpr Piece kKitchen[] = {
    Table(Side::kFar, 0.55f, 1.3f), Shelf(Side::kBack, 1.0f, 1.3f),
    Barrel(Side::kBack, -1.0f),     Sack(Side::kBack, -0.52f),
    Sack(Side::kNear, -1.0f),
};
constexpr Piece kStudy[] = {
    Rug(1.7f, 1.1f),
    Shelf(Side::kBack, -1.0f, 1.35f),
    Table(Side::kFar, 1.0f, 1.2f),
    Chest(Side::kNear, -1.0f),
    Shelf(Side::kBack, 1.0f, 1.2f),
};

std::span<const Piece> PiecesOf(world::Trade trade, uint32_t quirks) {
  switch (trade) {
    case world::TRADE_BOOK:
      return kBookshop;
    case world::TRADE_SWORD:
      return kArmory;
    case world::TRADE_POTION:
      return kApothecary;
    case world::TRADE_TANKARD:
      return kInn;
    case world::TRADE_SACK:
      return kStore;
    case world::TRADE_LOAF:
      return kBakery;
    case world::TRADE_FISH:
      return kFishmonger;
    case world::TRADE_BOOT:
      return kCobbler;
    case world::TRADE_HAMMER:
      return kSmithy;
    default:
      break;
  }
  switch (quirks / 4 % 3) {
    case 0:
      return kBedroom;
    case 1:
      return kKitchen;
    default:
      return kStudy;
  }
}

/// Places pieces from the corners on, each past the ones before it.
class Furnisher {
 public:
  Furnisher(const HouseRoom& room, uint32_t quirks)
      : inner_x_(room.half_x - HouseRoom::kWall - kGap),
        inner_z_(room.half_z - HouseRoom::kWall - kGap),
        far_(room.door > 0.0f || (room.door == 0.0f && quirks % 2 == 0)
                 ? -1.0f
                 : 1.0f) {
    // A body wide on each side of where it stands or walks in.
    constexpr float kAside = Storeys::kBody + 0.25f;
    free_ = {{.half_wide = 0.9f, .half_deep = 0.9f},
             {.across = room.door,
              .ahead = (room.half_z - 0.45f) / 2.0f,
              .half_wide = kAside,
              .half_deep = (room.half_z + 0.45f) / 2.0f}};
  }

  std::optional<Furniture> Place(const Piece& piece) const {
    Furniture item{.kind = piece.kind,
                   .wall = WallOf(piece.side),
                   .half_wide = piece.wide / 2.0f,
                   .half_deep = piece.deep / 2.0f,
                   .high = piece.high};
    if (piece.kind == Kind::kRug) {
      return item;
    }
    if (piece.side == Side::kBack) {
      item.across = -far_ * piece.along * (inner_x_ - item.half_wide);
      item.ahead = item.half_deep - inner_z_;
    } else {
      item.across = (piece.side == Side::kFar ? far_ : -far_) *
                    (inner_x_ - item.half_deep);
      item.ahead = piece.along * (inner_z_ - item.half_wide);
      Slide(item, piece.along > 0.0f ? -1.0f : 1.0f);
    }
    return Fits(item) ? std::optional(item) : std::nullopt;
  }

  void Add(const Furniture& item) { placed_.push_back(item); }

  std::vector<Furniture> Take() { return std::move(placed_); }

 private:
  Wall WallOf(Side side) const {
    if (side == Side::kBack) {
      return Wall::kBack;
    }
    return (side == Side::kFar) == (far_ > 0.0f) ? Wall::kRight : Wall::kLeft;
  }

  // Along its wall, out of the pieces that it overlaps.
  void Slide(Furniture& item, float way) const {
    for (const Furniture& other : placed_) {
      if (other.kind != Kind::kRug && item.Overlaps(other)) {
        item.ahead = other.ahead +
                     way * (other.Half().second + item.Half().second + kGap);
      }
    }
  }

  bool Fits(const Furniture& item) const {
    const auto [half_x, half_z] = item.Half();
    constexpr float kSlack = 1e-3f;
    if (std::abs(item.across) + half_x > inner_x_ + kSlack ||
        std::abs(item.ahead) + half_z > inner_z_ + kSlack) {
      return false;
    }
    const auto blocks = [&](const Furniture& other) {
      return other.kind != Kind::kRug && item.Overlaps(other);
    };
    return std::ranges::none_of(placed_, blocks) &&
           std::ranges::none_of(free_, blocks);
  }

  float inner_x_;
  float inner_z_;
  // Sign of `across` on the side away from the door.
  float far_;
  // Kept clear for bodies, in the middle and behind the door.
  std::vector<Furniture> free_;
  std::vector<Furniture> placed_;
};

}  // namespace

std::vector<Furniture> FurnitureOf(const HouseRoom& room, world::Trade trade,
                                   uint32_t quirks) {
  Furnisher furnisher(room, quirks);
  for (const Piece& piece : PiecesOf(trade, quirks)) {
    if (const std::optional<Furniture> item = furnisher.Place(piece)) {
      furnisher.Add(*item);
    }
  }
  return furnisher.Take();
}

}  // namespace nanommo
