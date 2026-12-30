#include "client/cinematics/prologue.h"

#include <string>
#include <vector>

#include "gtest/gtest.h"

#include "common/content/cinematics.h"
#include "common/content/content.h"

namespace nanommo {
namespace {

cinematics::Cinematic WithShots(const std::string& shots) {
  return ParseCinematics(
             "cinematics { id: 1 name: \"Dawn\" land: \"Meadows\" "
             "new_character: true " +
             shots + " }")
      ->at(1);
}

std::string Alone(const std::string& id) {
  return "shots { id: \"" + id + "\" seconds: 2 orbit { radius: 5 } } ";
}

std::string With(const std::string& id, bool you) {
  return "shots { id: \"" + id + "\" seconds: 2 orbit { radius: 5 } " +
         "players { id: 1 at { x: 1 z: 1 } " + (you ? "you: true" : "") +
         " } } ";
}

std::vector<std::string> Ids(const cinematics::Cinematic& cinematic) {
  std::vector<std::string> ids;
  for (const cinema::Shot& shot : cinematic.shots()) {
    ids.push_back(shot.id());
  }
  return ids;
}

using Shots = std::vector<std::string>;

TEST(Prologue, EndsBeforeTheFirstShotWithThePlayer) {
  const cinematics::Cinematic whole =
      WithShots(Alone("lake") + With("carpenter", false) + With("road", true) +
                Alone("town") + With("gate", true));
  EXPECT_EQ(Ids(PrologueOf(whole)), (Shots{"lake", "carpenter"}));
  EXPECT_EQ(Ids(ArrivalOf(whole)), (Shots{"road", "town", "gate"}));
  EXPECT_EQ(PrologueOf(whole).id(), whole.id());
}

TEST(Prologue, IsAllOrNothingAtTheEnds) {
  const cinematics::Cinematic without = WithShots(Alone("lake"));
  EXPECT_EQ(Ids(PrologueOf(without)), Shots{"lake"});
  EXPECT_EQ(Ids(ArrivalOf(without)), Shots());
  const cinematics::Cinematic at_once = WithShots(With("road", true));
  EXPECT_EQ(Ids(PrologueOf(at_once)), Shots());
  EXPECT_EQ(Ids(ArrivalOf(at_once)), Shots{"road"});
}

TEST(Prologue, TellsTheStoryOfTheGameUpToThePlayer) {
  const Content content = *ReadContent(NANOMMO_CONTENT);
  const cinematics::Cinematic& furrow = content.cinematics.at(1);
  ASSERT_TRUE(furrow.new_character());
  EXPECT_GE(PrologueOf(furrow).shots_size(), 3);
  EXPECT_GE(ArrivalOf(furrow).shots_size(), 1);
}

TEST(Prologue, PlaysAtTheFirstStart) {
  Settings first;
  first.graphics.quality = Quality::kHigh;
  EXPECT_TRUE(PrologueDue({}, first, false));
  EXPECT_FALSE(PrologueDue({}, first, true));
  EXPECT_FALSE(PrologueDue({.offline = true}, first, false));
  EXPECT_FALSE(PrologueDue({.watch = "data"}, first, false));
  EXPECT_FALSE(PrologueDue({.view = ""}, first, false));

  Settings seen = first;
  seen.prologue_seen = true;
  EXPECT_FALSE(PrologueDue({}, seen, false));
  Settings played = first;
  played.servers.last = "play.example.com:7800";
  EXPECT_FALSE(PrologueDue({}, played, false));
  Settings low = first;
  low.graphics.quality = Quality::kLow;
  EXPECT_FALSE(PrologueDue({}, low, false));
}

}  // namespace
}  // namespace nanommo
