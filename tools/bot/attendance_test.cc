#include "tools/bot/attendance.h"

#include <gtest/gtest.h>

namespace {

TEST(Attendance, LetsCharactersInAtOnceAndOutAfterTwoReads) {
  nanommo::Attendance attendance;
  EXPECT_FALSE(attendance.In("Ana"));
  attendance.Read({"Ana", "Bogdan"});
  EXPECT_TRUE(attendance.In("Ana"));
  EXPECT_EQ(attendance.count(), 2);
  attendance.Read({"Bogdan"});
  EXPECT_TRUE(attendance.In("Ana"));
  attendance.Read({"Bogdan"});
  EXPECT_FALSE(attendance.In("Ana"));
  EXPECT_TRUE(attendance.In("Bogdan"));
  EXPECT_EQ(attendance.count(), 1);
  attendance.Read({"Ana", "Bogdan"});
  EXPECT_TRUE(attendance.In("Ana"));
}

TEST(Attendance, KeepsThemInWhileAFileIsHalfWritten) {
  nanommo::Attendance attendance;
  attendance.Read({"Ana", "Bogdan"});
  for (int k = 0; k < 5; ++k) {
    attendance.Read({"Ana"});
    attendance.Read({"Ana", "Bogdan"});
    EXPECT_TRUE(attendance.In("Bogdan"));
  }
}

TEST(FollowShareOf, KeepsTheFollowersUnderTheMost) {
  EXPECT_FLOAT_EQ(nanommo::FollowShareOf(0.6f, 0, 200), 0.6f);
  EXPECT_FLOAT_EQ(nanommo::FollowShareOf(0.6f, 40, 50), 0.6f);
  EXPECT_FLOAT_EQ(nanommo::FollowShareOf(0.6f, 40, 200), 0.2f);
  EXPECT_FLOAT_EQ(nanommo::FollowShareOf(0.6f, 40, 0), 0.6f);
}

}  // namespace
