#include "client/ui/page_letters.h"

#include "gtest/gtest.h"

TEST(PageLetters, LeaveTheIconsAndTheFallbackToTheGame) {
  EXPECT_TRUE(nanommo::LetterOfThePage(0x3042));
  EXPECT_TRUE(nanommo::LetterOfThePage(0x6F22));
  EXPECT_TRUE(nanommo::LetterOfThePage(0xD55C));
  EXPECT_TRUE(nanommo::LetterOfThePage(0xFF01));
  EXPECT_FALSE(nanommo::LetterOfThePage('\n'));
  EXPECT_FALSE(nanommo::LetterOfThePage(0x9F));
  EXPECT_FALSE(nanommo::LetterOfThePage(0xD800));
  EXPECT_FALSE(nanommo::LetterOfThePage(0xF004));
  EXPECT_FALSE(nanommo::LetterOfThePage(0xFFFD));
}
