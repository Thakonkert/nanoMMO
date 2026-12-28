#include "machine-learning/run_folder.h"

#include <algorithm>
#include <filesystem>  // NOLINT(build/c++17)
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "gmock/gmock.h"
#include "gtest/gtest.h"

namespace nanommo {
namespace {

using ::testing::ElementsAre;

constexpr char kSpidersPolicy[] = NANOMMO_RL_FOLDER "/spider/policy.json";

std::vector<Checkpoint> EachTwoMillion(int count) {
  std::vector<Checkpoint> all;
  all.reserve(count);
  for (int i = 1; i <= count; i++) all.push_back({.millions = 2 * i});
  return all;
}

std::vector<int> Millions(const std::vector<Checkpoint>& checkpoints) {
  std::vector<int> millions;
  millions.reserve(checkpoints.size());
  for (const Checkpoint& c : checkpoints) millions.push_back(c.millions);
  return millions;
}

TEST(CheckpointsTest, AreInTheOrderOfTheirSteps) {
  const std::filesystem::path folder =
      std::filesystem::path(testing::TempDir()) / "checkpoints-in-order";
  std::filesystem::create_directories(folder);
  for (const char* name : {"100M.json", "02M.json", "20M.json", "policy.json",
                           "training.csv", "xM.json", "M.json"}) {
    std::ofstream(folder / name) << "{}";
  }
  EXPECT_THAT(Millions(Checkpoints(folder)), ElementsAre(2, 20, 100));
}

TEST(CheckpointsTest, AreNoneWithoutAFolder) {
  EXPECT_TRUE(Checkpoints("no such folder").empty());
}

TEST(SpreadTest, IsAllOfAFew) {
  EXPECT_THAT(Millions(Spread(EachTwoMillion(3), 8)), ElementsAre(2, 4, 6));
}

TEST(SpreadTest, HasTheFirstTheLastAndMoreOfTheEarlyOnes) {
  EXPECT_THAT(Millions(Spread(EachTwoMillion(25), 6)),
              ElementsAre(2, 4, 8, 14, 26, 50));
}

TEST(SpreadTest, AddsTheUntrainedPolicyToTheSpread) {
  std::vector<Checkpoint> all = EachTwoMillion(25);
  all.insert(all.begin(), Checkpoint{.millions = 0});
  EXPECT_THAT(Millions(Spread(all, 7)), ElementsAre(0, 2, 4, 8, 14, 26, 50));
  EXPECT_THAT(Millions(Spread(all, 2)), ElementsAre(0, 50));
}

TEST(SpreadTest, HasNoneTwice) {
  for (int size = 1; size <= 30; size++) {
    for (int count = 1; count <= 12; count++) {
      const std::vector<int> chosen =
          Millions(Spread(EachTwoMillion(size), count));
      EXPECT_EQ(chosen.size(), std::min(size, count));
      EXPECT_EQ(chosen.back(), 2 * size);
      for (size_t i = 1; i < chosen.size(); i++) {
        EXPECT_LT(chosen[i - 1], chosen[i]);
      }
    }
  }
}

TEST(ReadProgressTest, SkipsALineThatIsStillBeingWritten) {
  std::istringstream csv(
      "steps,reward,length,seconds\n"
      "1000000,-174.7,423.8,0\n"
      "2000000,1843.3,1000.0,145\n"
      "3000000,18");
  const std::vector<Progress> rows = ReadProgress(csv);
  ASSERT_EQ(rows.size(), 2);
  EXPECT_DOUBLE_EQ(rows[1].millions, 2);
  EXPECT_DOUBLE_EQ(rows[1].reward, 1843.3);
}

TEST(AveragedTest, KeepsAFewRowsAndAveragesMore) {
  const std::vector<Progress> rows = {{1, 10}, {2, 20}, {3, 30}, {4, 50}};
  EXPECT_EQ(Averaged(rows, 10).size(), 4);
  const std::vector<Progress> halves = Averaged(rows, 2);
  ASSERT_EQ(halves.size(), 2);
  EXPECT_DOUBLE_EQ(halves[0].millions, 1.5);
  EXPECT_DOUBLE_EQ(halves[1].reward, 40);
  EXPECT_TRUE(Averaged({}, 10).empty());
}

TEST(RunFolderTest, LoadsACheckpointOnceItIsWholeAndOneAtATime) {
  const std::filesystem::path folder =
      std::filesystem::path(testing::TempDir()) / "run-that-trains";
  std::filesystem::remove_all(folder);
  RunFolder run(folder);
  EXPECT_FALSE(run.Read());

  std::filesystem::create_directories(folder);
  std::ifstream file(kSpidersPolicy);
  std::stringstream policy;
  policy << file.rdbuf();
  std::ofstream(folder / "02M.json") << policy.str().substr(0, 1000);
  EXPECT_FALSE(run.Read());
  EXPECT_TRUE(run.known().empty());

  std::ofstream(folder / "02M.json") << policy.str();
  std::ofstream(folder / "04M.json") << policy.str();
  EXPECT_TRUE(run.Read());
  EXPECT_EQ(run.known().size(), 1);
  EXPECT_TRUE(run.Read());
  EXPECT_FALSE(run.Read());
  EXPECT_THAT(Millions(run.Chosen(8)), ElementsAre(2, 4));
  EXPECT_EQ(run.known().at(4).walk.legs, 8);
}

TEST(MeasureWalkTest, FindsTheTrainedPoliciesWalkingOnAllTheirLegs) {
  for (const char* path :
       {kSpidersPolicy, NANOMMO_RL_FOLDER "/bone-hound/policy.json"}) {
    const Policy policy = LoadPolicy(path);
    const Walk walk = MeasureWalk(policy);
    EXPECT_NEAR(walk.speed, policy.creature->easy.forward, 0.1) << path;
    EXPECT_EQ(walk.legs, policy.creature->legs.size()) << path;
  }
}

}  // namespace
}  // namespace nanommo
