#include "client/figures/misses.h"

#include <cstdint>
#include <vector>

#include "gtest/gtest.h"

namespace {

nanommo::Contact Blow() {
  return {.player = 1, .struck = {7, 8}, .rivals = {7}};
}

}  // namespace

TEST(Misses, TakesTheMissedTargetOutOfOneContact) {
  nanommo::Misses misses;
  misses.Add(1, 7, true);
  misses.Add(2, 8, true);
  nanommo::Contact first = Blow();
  misses.TakeFrom(first);
  EXPECT_EQ(first.struck, std::vector<uint32_t>{8});
  EXPECT_EQ(first.rivals, std::vector<uint32_t>{7});
  nanommo::Contact second = Blow();
  misses.TakeFrom(second);
  EXPECT_EQ(second.struck, (std::vector<uint32_t>{7, 8}));
}

TEST(Misses, TellsAPlayerFromAMonsterWithTheSameId) {
  nanommo::Misses misses;
  misses.Add(1, 7, false);
  nanommo::Contact contact = Blow();
  misses.TakeFrom(contact);
  EXPECT_EQ(contact.struck, (std::vector<uint32_t>{7, 8}));
  EXPECT_TRUE(contact.rivals.empty());
}

TEST(Misses, ForgetsAMissWhoseBlowWasNotDrawn) {
  nanommo::Misses misses;
  misses.Add(1, 7, true);
  misses.Update(0.6f);
  nanommo::Contact contact = Blow();
  misses.TakeFrom(contact);
  EXPECT_EQ(contact.struck, (std::vector<uint32_t>{7, 8}));
}
