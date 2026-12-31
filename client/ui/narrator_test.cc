#include "client/ui/narrator.h"

#include <memory>
#include <string>
#include <vector>

#include "gtest/gtest.h"

#include "client/platform/voice.h"

namespace {

using nanommo::Narrator;
using About = nanommo::Narrator::About;
using Lines = std::vector<std::string>;

struct Heard {
  std::vector<std::string> lines;
  bool speaking = false;
  int hushed = 0;
  nanommo::Voice::Manner manner;
};

class FakeVoice final : public nanommo::Voice {
 public:
  explicit FakeVoice(Heard* heard) : heard_(heard) {}
  void Speak(const std::string& text, const Manner& manner) override {
    heard_->lines.push_back(text);
    heard_->manner = manner;
    heard_->speaking = true;
  }
  bool Speaking() override { return heard_->speaking; }
  void Hush() override {
    heard_->speaking = false;
    ++heard_->hushed;
  }

 private:
  Heard* heard_;
};

class NarratorTest : public testing::Test {
 protected:
  NarratorTest() : narrator_(std::make_unique<FakeVoice>(&heard_)) {
    narrator_.Set(true, {});
  }

  void Finish(int lines) {
    for (int i = 0; i < lines; ++i) {
      heard_.speaking = false;
      narrator_.Update();
    }
  }

  Heard heard_;
  Narrator narrator_;
};

TEST_F(NarratorTest, ReadsOneLineAfterTheOther) {
  narrator_.Say(About::kNews, "one");
  narrator_.Say(About::kNews, "two");
  narrator_.Update();
  narrator_.Update();
  EXPECT_EQ(heard_.lines, (Lines{"one"}));
  Finish(1);
  EXPECT_EQ(heard_.lines, (Lines{"one", "two"}));
}

TEST_F(NarratorTest, ReplacesTheLineThatWaitsAboutTheSame) {
  narrator_.Say(About::kNews, "a level");
  narrator_.Update();
  narrator_.Follow(About::kTarget, "a skeleton");
  narrator_.Follow(About::kTarget, "a stag");
  narrator_.Follow(About::kHealth, "half");
  Finish(3);
  EXPECT_EQ(heard_.lines, (Lines{"a level", "a stag", "half"}));
}

TEST_F(NarratorTest, CutsInForTheFocusAndGoesOnAfterIt) {
  narrator_.Say(About::kNews, "a long story");
  narrator_.Say(About::kNews, "more news");
  narrator_.Update();
  narrator_.Follow(About::kFocus, "Less motion, Off");
  EXPECT_EQ(heard_.hushed, 1);
  narrator_.Follow(About::kFocus, "Less motion, On");
  narrator_.Update();
  EXPECT_TRUE(heard_.manner.urgent);
  Finish(1);
  EXPECT_FALSE(heard_.manner.urgent);
  EXPECT_EQ(heard_.lines,
            (Lines{"a long story", "Less motion, On", "more news"}));
}

TEST_F(NarratorTest, ReadsTheWindowBeforeItsFirstControl) {
  narrator_.Follow(About::kWindow, "Sound");
  narrator_.Follow(About::kFocus, "Volume, 50%");
  Finish(2);
  EXPECT_EQ(heard_.lines, (Lines{"Sound", "Volume, 50%"}));
}

TEST_F(NarratorTest, ReadsAStateOnceUntilItChanges) {
  for (int i = 0; i < 3; ++i) {
    narrator_.Follow(About::kFocus, "Empty", 1);
    Finish(1);
  }
  EXPECT_EQ(heard_.lines, (Lines{"Empty"}));
  narrator_.Follow(About::kFocus, "Empty", 2);
  Finish(1);
  EXPECT_EQ(heard_.lines, (Lines{"Empty", "Empty"}));
}

TEST_F(NarratorTest, ForgetsAHintThatIsGoneBeforeItsTurn) {
  narrator_.Say(About::kNews, "news");
  narrator_.Update();
  narrator_.Follow(About::kHint, "F, Talk");
  narrator_.Follow(About::kHint, "");
  Finish(2);
  EXPECT_EQ(heard_.lines, (Lines{"news"}));
}

TEST_F(NarratorTest, KeepsTheNewestLinesOfALoudChat) {
  narrator_.Say(About::kNews, "news");
  narrator_.Update();
  for (const char* line : {"1", "2", "3", "4", "5", "6"}) {
    narrator_.Say(About::kChat, line);
  }
  Finish(8);
  EXPECT_EQ(heard_.lines, (Lines{"news", "3", "4", "5", "6"}));
}

TEST_F(NarratorTest, IsSilentWhenItIsOffOrHushed) {
  narrator_.Say(About::kNews, "one");
  narrator_.Hush();
  narrator_.Update();
  narrator_.Set(false, {});
  narrator_.Say(About::kNews, "two");
  Finish(2);
  EXPECT_TRUE(heard_.lines.empty());
}

TEST_F(NarratorTest, WritesAllLinesAtOnceForAScreenReader) {
  narrator_.Set(true, {.aloud = false});
  narrator_.Say(About::kNews, "one");
  narrator_.Say(About::kChat, "two");
  Finish(2);
  EXPECT_EQ(heard_.lines, (Lines{"one", "two"}));
}

}  // namespace
