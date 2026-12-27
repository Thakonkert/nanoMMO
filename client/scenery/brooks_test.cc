#include "client/scenery/brooks.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

#include <gtest/gtest.h>
#include <raymath.h>

#include "client/scenery/falls.h"
#include "client/scenery/survey.h"
#include "common/content/world.h"
#include "common/terrain/lands.h"
#include "common/terrain/sky_islands.h"
#include "common/terrain/terrain.h"

namespace {

struct Land {
  Land()
      : world(*nanommo::ReadWorld(NANOMMO_CONTENT)),
        terrain(1, nanommo::ShapeOf(world, 0)),
        survey(terrain, nanommo::LandOf(world, 0), 0),
        brooks(nanommo::BrooksOf(terrain, survey)) {}

  nanommo::world::World world;
  nanommo::Terrain terrain;
  nanommo::Survey survey;
  std::vector<nanommo::Brook> brooks;
};

TEST(Brooks, RunFromTheFallsDownToWater) {
  const Land land;
  ASSERT_GE(land.brooks.size(), 3u);
  for (const nanommo::Brook& brook : land.brooks) {
    ASSERT_GT(brook.steps.size(), 10u);
    float lowest = brook.steps.front().at.y;
    for (std::size_t k = 1; k < brook.steps.size(); ++k) {
      EXPECT_LT(brook.steps[k].at.y, lowest + 0.4f);
      EXPECT_LT(Vector3Distance(brook.steps[k].at, brook.steps[k - 1].at),
                1.5f);
      lowest = std::min(lowest, brook.steps[k].at.y);
    }
    EXPECT_LT(brook.steps.back().at.y, nanommo::Terrain::kSeaLevel + 0.1f);
  }
}

TEST(Brooks, KeepClearOfTrunksAndHouses) {
  const Land land;
  for (const nanommo::Brook& brook : land.brooks) {
    for (const nanommo::Brook::Step& step : brook.steps) {
      if (step.at.y > nanommo::Terrain::kSeaLevel) {
        EXPECT_TRUE(land.terrain.GroundFree(step.at.x, step.at.z))
            << step.at.x << " " << step.at.z;
      }
    }
  }
}

TEST(Brooks, BeginInAPoolWiderThanTheFootOfTheFall) {
  const Land land;
  const std::vector<nanommo::SkyStream>& streams =
      land.terrain.sky()->streams();
  for (const nanommo::Brook& brook : land.brooks) {
    const nanommo::Brook::Pool& pool = brook.pool;
    SCOPED_TRACE(brook.stream);
    EXPECT_FLOAT_EQ(pool.radius,
                    nanommo::PoolUnder(streams[brook.stream].width));
    EXPECT_GT(land.survey.ToTree(pool.at.x, pool.at.z), pool.radius);
    for (int k = 0; k < 16; ++k) {
      const float turn = 2.0f * PI * static_cast<float>(k) / 16.0f;
      const float x = pool.at.x + pool.radius * std::cos(turn);
      const float z = pool.at.z + pool.radius * std::sin(turn);
      EXPECT_TRUE(land.terrain.GroundFree(x, z)) << x << " " << z;
      EXPECT_LT(brook.Away(x, z, 1.0f), 0.01f);
    }
  }
}

TEST(Brooks, KeepPlantsOutOfTheirWater) {
  Land land;
  land.survey.Add(land.brooks);
  for (const nanommo::Brook& brook : land.brooks) {
    for (const nanommo::Brook::Step& step : brook.steps) {
      EXPECT_FALSE(land.survey.Free(step.at.x, step.at.z));
      EXPECT_LT(land.survey.ToWater(step.at.x, step.at.z), 1.0f);
      EXPECT_LT(brook.Away(step.at.x, step.at.z, 2.0f), 0.0f);
    }
  }
}

}  // namespace
