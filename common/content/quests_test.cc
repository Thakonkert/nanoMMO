#include "common/content/quests.h"

#include <cstdint>
#include <vector>

#include "gtest/gtest.h"

namespace nanommo {
namespace {

quests::Quest Faces() {
  return ParseQuests(R"pb(
           quests {
             id: 1
             name: "Faces"
             giver: 5
             land: "Meadows"
             meet { npc: 5 text: "Hello!" }
             meet { npc: 1 stage: 1 text: "Mind the gate." }
             meet { npc: 3 stage: 1 text: "Mind your health." }
           }
         )pb")
      ->at(1);
}

TEST(Quests, CountsThePeopleMetWhateverTheirOrder) {
  const quests::Quest faces = Faces();
  EXPECT_EQ(GoalOf(faces), 3u);
  EXPECT_EQ(ReachedOf(faces, 0b000), 0u);
  EXPECT_EQ(ReachedOf(faces, 0b101), 2u);
  EXPECT_FALSE(Finished(faces, 0b011));
  EXPECT_TRUE(Finished(faces, 0b111));
}

TEST(Quests, WaitsForAStageOnceTheOnesBeforeAreDone) {
  const quests::Quest faces = Faces();
  EXPECT_EQ(Waiting(faces, 0b000), (std::vector<int>{0}));
  EXPECT_EQ(Waiting(faces, 0b001), (std::vector<int>{1, 2}));
  EXPECT_EQ(Waiting(faces, 0b101), (std::vector<int>{1}));
  EXPECT_TRUE(Waiting(faces, 0b111).empty());
}

TEST(Quests, CountsThePlacesVisitedWhateverTheirOrder) {
  quests::Quest walk;
  walk.add_visit()->set_radius(12.0f);
  walk.add_visit();
  EXPECT_EQ(GoalOf(walk), 2u);
  EXPECT_EQ(ReachedOf(walk, 0b10), 1u);
  EXPECT_EQ(Unvisited(walk, 0b10), (std::vector<int>{0}));
  EXPECT_FALSE(Finished(walk, 0b10));
  EXPECT_TRUE(Finished(walk, 0b11));
  EXPECT_TRUE(Waiting(walk, 0b00).empty());
  EXPECT_FLOAT_EQ(RadiusOf(walk.visit(0)), 12.0f);
  EXPECT_FLOAT_EQ(RadiusOf(walk.visit(1)), 6.0f);
}

TEST(Quests, CountsTheKillsUpToTheirGoal) {
  quests::Quest bones;
  bones.mutable_kill()->set_monster(1);
  bones.mutable_kill()->set_count(3);
  EXPECT_EQ(GoalOf(bones), 3u);
  EXPECT_EQ(ReachedOf(bones, 2), 2u);
  EXPECT_FALSE(Finished(bones, 2));
  EXPECT_TRUE(Finished(bones, 3));
  EXPECT_TRUE(Waiting(bones, 0).empty());
}

TEST(Quests, TakesPlaceInItsLandOrInAll) {
  quests::Quest faces = Faces();
  EXPECT_TRUE(TakesPlaceIn(faces, "Meadows"));
  EXPECT_FALSE(TakesPlaceIn(faces, "Ashlands"));
  faces.clear_land();
  EXPECT_TRUE(TakesPlaceIn(faces, "Ashlands"));
}

}  // namespace
}  // namespace nanommo
