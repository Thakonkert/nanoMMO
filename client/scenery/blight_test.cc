#include "client/scenery/blight.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include <raylib.h>
#include "gtest/gtest.h"

#include "client/render/cells.h"
#include "common/content/world.h"
#include "common/terrain/blight.h"
#include "common/terrain/terrain.h"

namespace {

using nanommo::Blighted;
using nanommo::Cuboid;
using nanommo::Terrain;

Terrain Meadows() {
  return Terrain(1, nanommo::ShapeOf(*nanommo::ReadWorld(NANOMMO_CONTENT), 0));
}

Blighted Whole(uint32_t id) {
  return {.id = id, .x = 70.0f, .z = 20.0f, .radius = 6.0f, .grown = 1.0f};
}

bool Over(const std::vector<Cuboid>& cells, float x, float z) {
  for (const Cuboid& cell : cells) {
    if (std::abs(x - cell.middle.x) <= cell.half.x &&
        std::abs(z - cell.middle.z) <= cell.half.z) {
      return true;
    }
  }
  return false;
}

TEST(Blight, HasCellsWhereThePatchHurtsAlone) {
  const Terrain terrain = Meadows();
  for (uint32_t id = 1; id < 6; ++id) {
    const Blighted patch = Whole(id);
    const std::vector<Cuboid> cells = nanommo::Overrun(terrain, patch);
    int hurts = 0;
    constexpr float kPitch = nanommo::kBlightPitch;
    for (float z = 11.0f + 0.5f * kPitch; z < 29.0f; z += kPitch) {
      for (float x = 61.0f + 0.5f * kPitch; x < 79.0f; x += kPitch) {
        const bool covers = nanommo::Covers(patch, x, z);
        ASSERT_EQ(Over(cells, x, z), covers) << id << ' ' << x << ' ' << z;
        hurts += covers ? 1 : 0;
      }
    }
    EXPECT_GT(hurts, 120) << id;
  }
}

TEST(Blight, StaysOverTheGroundAndUnderTheHip) {
  const Terrain terrain = Meadows();
  float tallest = 0.0f;
  for (uint32_t id = 1; id < 6; ++id) {
    for (const Cuboid& cell : nanommo::Overrun(terrain, Whole(id))) {
      const float over = cell.middle.y + cell.half.y -
                         terrain.Height(cell.middle.x, cell.middle.z);
      EXPECT_GT(over, 0.0f) << id;
      EXPECT_LT(over, 1.2f) << id;
      tallest = std::max(tallest, over);
    }
  }
  EXPECT_GT(tallest, 0.5f);
}

TEST(Blight, HangsLooseCellsOverAPatchWithFog) {
  const Terrain terrain = Meadows();
  Blighted patch = Whole(3);
  const std::size_t without = nanommo::Overrun(terrain, patch).size();
  patch.fog = true;
  std::size_t loose = 0;
  const std::vector<Cuboid> cells = nanommo::Overrun(terrain, patch);
  for (const Cuboid& cell : cells) {
    if (cell.loose) {
      ++loose;
      EXPECT_TRUE(nanommo::Covers(patch, cell.middle.x, cell.middle.z));
      EXPECT_GT(cell.middle.y - cell.half.y,
                terrain.Height(cell.middle.x, cell.middle.z));
    }
  }
  EXPECT_GT(loose, 5);
  EXPECT_EQ(cells.size(), without + loose);
}

TEST(Blight, CutsTheGrassUnderAPatchAndLowBesideIt) {
  constexpr int kSide = nanommo::Blight::kSide;
  const std::vector<uint8_t> left = nanommo::GrassLeft(Whole(2));
  ASSERT_EQ(left.size(), 4 * kSide * kSide);
  int gone = 0;
  int low = 0;
  for (std::size_t square = 0; square < left.size(); square += 4) {
    gone += left[square] == 0 ? 1 : 0;
    low += left[square] > 0 && left[square] < 128 ? 1 : 0;
  }
  EXPECT_GT(gone, 120);
  EXPECT_GT(low, 40);
  EXPECT_EQ(left.front(), 255);
  EXPECT_EQ(left[left.size() - 4], 255);
}

}  // namespace
