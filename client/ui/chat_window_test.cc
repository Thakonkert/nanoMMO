#include "client/ui/chat_window.h"

#include <deque>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "gtest/gtest.h"

#include "client/ui/events_window.h"

TEST(ChatWindow, ARefusalLeavesAfterTenSecondsAndOtherLinesStay) {
  nanommo::protocol::Chat line;
  line.set_at(1000);
  EXPECT_FALSE(nanommo::Lapsed(line, 5000));
  line.set_refused(true);
  EXPECT_FALSE(nanommo::Lapsed(line, 1010));
  EXPECT_TRUE(nanommo::Lapsed(line, 1011));
  line.clear_at();
  EXPECT_FALSE(nanommo::Lapsed(line, 5000));
}

TEST(ChatWindow, HasTheNewestRefusalForTheMenu) {
  std::deque<nanommo::protocol::Chat> lines;
  EXPECT_EQ(nanommo::LastRefusal(lines, 1000), nullptr);
  for (const int64_t at : {1000, 1004}) {
    lines.emplace_back().set_at(at);
    lines.back().set_refused(true);
  }
  lines.emplace_back().set_at(1005);
  EXPECT_EQ(nanommo::LastRefusal(lines, 1006), &lines[1]);
  EXPECT_EQ(nanommo::LastRefusal(lines, 1015), nullptr);
}

TEST(ChatWindow, KeepsTheHelpWhereItWasAskedFor) {
  const auto said = [](const std::string& text) {
    nanommo::protocol::Chat line;
    line.set_text(text);
    return line;
  };
  std::deque<nanommo::protocol::Chat> lines = {said("one"), said("two")};
  nanommo::HelpSpot help;
  EXPECT_EQ(help.In(lines), std::nullopt);
  help.Ask();
  EXPECT_EQ(help.In(lines), 2u);
  lines.push_back(said("three"));
  lines.push_back(said("four"));
  EXPECT_EQ(help.In(lines), 2u);
  lines.pop_front();
  EXPECT_EQ(help.In(lines), 1u);
  help.Ask();
  EXPECT_EQ(help.In(lines), 3u);
  lines = {said("five")};
  EXPECT_EQ(help.In(lines), std::nullopt);
}

TEST(ChatWindow, HasTheHelpFirstIfItWasAskedForInAnEmptyChat) {
  std::deque<nanommo::protocol::Chat> lines;
  nanommo::HelpSpot help;
  help.Ask();
  EXPECT_EQ(help.In(lines), 0u);
  lines.emplace_back().set_text("one");
  EXPECT_EQ(help.In(lines), 0u);
}

TEST(ChatWindow, NamesTheItemALineLinksWhereItsTextHasBrackets) {
  const nanommo::ItemTable items;
  nanommo::items::Stack stack;
  stack.set_item(999999);
  stack.set_count(1);
  EXPECT_EQ(nanommo::LinkedText("look at [] here", stack, items),
            "look at [something] here");
  EXPECT_EQ(nanommo::LinkedText("look ", stack, items), "look [something]");
}

TEST(ChatWindow, BringsBackTheLinesSentWithUpAndDown) {
  nanommo::FieldHistory history;
  EXPECT_EQ(history.Up("draft"), std::nullopt);
  history.Add("one");
  history.Add("two");
  history.Add("two");
  EXPECT_EQ(history.Up("draft"), "two");
  EXPECT_EQ(history.Up("two"), "one");
  EXPECT_EQ(history.Up("one"), std::nullopt);
  EXPECT_EQ(history.Down(), "two");
  EXPECT_EQ(history.Down(), "draft");
  EXPECT_EQ(history.Down(), std::nullopt);
  for (int line = 0; line < 30; ++line) {
    history.Add(std::to_string(line));
  }
  int back = 0;
  while (history.Up("")) {
    ++back;
  }
  EXPECT_EQ(back, nanommo::FieldHistory::kKept);
}

TEST(ChatWindow, TabFinishesACommandOrAName) {
  const std::vector<std::string> commands = {"/roll", "/report", "/wave"};
  const std::vector<std::string> names = {"Morgan", "Morrigan", "Arthur"};
  EXPECT_EQ(nanommo::Completed("/ro", commands, names), "/roll ");
  EXPECT_EQ(nanommo::Completed("/r", commands, names), "/r");
  EXPECT_EQ(nanommo::Completed("/w", commands, names), "/wave ");
  EXPECT_EQ(nanommo::Completed("/w ar", commands, names), "/w Arthur ");
  EXPECT_EQ(nanommo::Completed("hi mor", commands, names), "hi Mor");
  EXPECT_EQ(nanommo::Completed("hi morg", commands, names), "hi Morgan ");
  EXPECT_EQ(nanommo::Completed("hi zed", commands, names), "hi zed");
  EXPECT_EQ(nanommo::Completed("hi ", commands, names), "hi ");
}

TEST(ChatWindow, NamesThePlaceALineMarksWhereItsTextHasBraces) {
  nanommo::protocol::Mark mark;
  mark.set_land(0);
  mark.set_x(12.4f);
  mark.set_z(-39.6f);
  EXPECT_EQ(nanommo::MarkName(mark), "[Meadows 12, -40]");
  EXPECT_EQ(nanommo::MarkedText("meet at {} soon", mark),
            "meet at [Meadows 12, -40] soon");
  EXPECT_EQ(nanommo::MarkedText("here", mark), "here [Meadows 12, -40]");
  mark.set_land(9999);
  EXPECT_EQ(nanommo::MarkName(mark), "[somewhere 12, -40]");
}

TEST(ChatWindow, SendsTheMarkInTheFieldAsBraces) {
  nanommo::ChatWindow chat;
  nanommo::protocol::Mark here;
  here.set_x(3.0f);
  here.set_z(4.0f);
  chat.Mark(here);
  std::string line = "come to [Meadows 3, 4] now";
  EXPECT_TRUE(chat.TakeMark(line));
  EXPECT_EQ(line, "come to {} now");
  EXPECT_FALSE(chat.TakeMark(line));
  chat.Mark(here);
  std::string plain = "come now";
  EXPECT_FALSE(chat.TakeMark(plain));
}

TEST(ChatWindow, PutsALineInTheTabsOfItsChannel) {
  using nanommo::ChatTab;
  nanommo::protocol::Chat guild;
  guild.set_name("Bob");
  guild.set_channel(nanommo::protocol::CHANNEL_GUILD);
  EXPECT_TRUE(nanommo::InTab(guild, ChatTab::kAll, true));
  EXPECT_TRUE(nanommo::InTab(guild, ChatTab::kGuild, true));
  EXPECT_FALSE(nanommo::InTab(guild, ChatTab::kWhispers, true));
  EXPECT_FALSE(nanommo::InTab(guild, ChatTab::kServer, true));
  nanommo::protocol::Chat whisper;
  whisper.set_name("Bob");
  whisper.set_channel(nanommo::protocol::CHANNEL_WHISPER);
  EXPECT_TRUE(nanommo::InTab(whisper, ChatTab::kWhispers, true));
  nanommo::protocol::Chat notice;
  notice.mutable_message()->set_text("You're talking too fast.");
  EXPECT_TRUE(nanommo::InTab(notice, ChatTab::kServer, true));
  EXPECT_FALSE(nanommo::InTab(notice, ChatTab::kGuild, true));
  nanommo::protocol::Chat wave;
  wave.set_channel(nanommo::protocol::CHANNEL_NEARBY);
  EXPECT_FALSE(nanommo::InTab(wave, ChatTab::kServer, true));
  EXPECT_TRUE(nanommo::InTab(wave, ChatTab::kAll, true));
}

TEST(ChatWindow, ShowsARefusalWhileTheEventsHaveAWindowOfTheirOwn) {
  using nanommo::ChatTab;
  nanommo::protocol::Chat loot;
  loot.mutable_message()->set_text("The $0 dropped $1.");
  EXPECT_FALSE(nanommo::InTab(loot, ChatTab::kAll, false));
  EXPECT_FALSE(nanommo::InTab(loot, ChatTab::kServer, false));
  nanommo::protocol::Chat refusal;
  refusal.mutable_message()->set_text("Nobody can stand there.");
  refusal.set_refused(true);
  EXPECT_TRUE(nanommo::InTab(refusal, ChatTab::kAll, false));
  EXPECT_TRUE(nanommo::InTab(refusal, ChatTab::kServer, false));
  EXPECT_FALSE(nanommo::InTab(refusal, ChatTab::kGuild, false));
  EXPECT_EQ(
      nanommo::ChatWindow::Unread({refusal, loot, loot}, std::nullopt, false),
      1u);
}

TEST(ChatWindow, FindsThePlayersNameAsAWordInAnotherPlayersLine) {
  nanommo::protocol::Chat line;
  line.set_name("Bob");
  line.set_text("hey ALICE, over here");
  EXPECT_TRUE(nanommo::Mentions(line, "Alice"));
  line.set_text("alice");
  EXPECT_TRUE(nanommo::Mentions(line, "Alice"));
  line.set_text("malice aforethought");
  EXPECT_FALSE(nanommo::Mentions(line, "Alice"));
  line.set_text("alice here");
  line.set_name("alice");
  EXPECT_FALSE(nanommo::Mentions(line, "Alice"));
  line.set_name("");
  EXPECT_FALSE(nanommo::Mentions(line, "Alice"));
  line.set_npc(3);
  EXPECT_FALSE(nanommo::Mentions(line, "Alice"));
  EXPECT_FALSE(nanommo::Mentions(line, ""));
}
