#include "client/net/inbox.h"

#include <cstdint>
#include <deque>
#include <string>

#include "gtest/gtest.h"

#include "common/protocol/nanommo.pb.h"

namespace nanommo {
namespace {
TEST(Inbox, FilesEachKindOfMessageWhereTheGameReadsIt) {
  Inbox inbox;
  protocol::World chat;
  chat.add_chat()->set_text("hello");
  protocol::World bag;
  bag.mutable_inventory()->set_gold(7);
  protocol::World events;
  events.add_events();
  protocol::World move;
  move.mutable_move()->set_port(7778);
  protocol::World duel;
  duel.mutable_duel()->set_opponent("bob");
  protocol::World friends;
  friends.mutable_friends()->add_friends()->set_name("ada");
  protocol::World drops;
  drops.mutable_drops()->add_items()->set_id(4);
  protocol::World taken;
  taken.mutable_drops()->add_items()->set_id(5);
  taken.mutable_drops()->add_taken(4);
  taken.mutable_drops()->add_takers(9);
  for (const protocol::World& message :
       {chat, bag, events, move, duel, friends, drops, taken}) {
    ASSERT_TRUE(inbox.Take(message.SerializeAsString()).ok());
  }
  ASSERT_EQ(inbox.chat().size(), 1u);
  EXPECT_EQ(inbox.chat()[0].text(), "hello");
  EXPECT_EQ(inbox.inventory().gold(), 7u);
  EXPECT_EQ(inbox.TakeEvents().size(), 1u);
  EXPECT_TRUE(inbox.TakeEvents().empty());
  ASSERT_TRUE(inbox.move().has_value());
  EXPECT_EQ(inbox.move()->port(), 7778u);
  EXPECT_EQ(inbox.duel().opponent(), "bob");
  ASSERT_EQ(inbox.friends().friends_size(), 1);
  EXPECT_EQ(inbox.friends().friends(0).name(), "ada");
  EXPECT_EQ(inbox.drops().all().size(), 1u);
  EXPECT_TRUE(inbox.drops().all().contains(5));
  EXPECT_EQ(inbox.TakeTaken().size(), 1u);
}

TEST(Inbox, KeepsTheChatFromBeforeAMove) {
  Inbox inbox;
  protocol::World here;
  here.add_chat()->set_text("Welcome back.");
  ASSERT_TRUE(inbox.Take(here.SerializeAsString()).ok());
  std::deque<protocol::Chat> earlier(2);
  earlier[0].set_text("Campus Martius closes in a minute.");
  earlier[1].set_text("Campus Martius has closed.");
  inbox.KeepChat(earlier);
  ASSERT_EQ(inbox.chat().size(), 3u);
  EXPECT_EQ(inbox.chat()[0].text(), "Campus Martius closes in a minute.");
  EXPECT_EQ(inbox.chat()[1].text(), "Campus Martius has closed.");
  EXPECT_EQ(inbox.chat()[2].text(), "Welcome back.");
  inbox.KeepChat(std::deque<protocol::Chat>(200));
  EXPECT_EQ(inbox.chat().size(), 100u);
  EXPECT_EQ(inbox.chat().back().text(), "Welcome back.");
}

TEST(Inbox, KeepsARefusalThatRepeatsOnce) {
  const auto refusal = [](const std::string& text, int64_t at) {
    protocol::World world;
    protocol::Chat& line = *world.add_chat();
    line.set_text(text);
    line.set_refused(true);
    line.set_at(at);
    return world.SerializeAsString();
  };
  Inbox inbox;
  for (const int64_t at : {100, 101, 102}) {
    ASSERT_TRUE(inbox.Take(refusal("You need a Pickaxe.", at)).ok());
    ASSERT_TRUE(inbox.Take(refusal("You're too fast.", at)).ok());
  }
  ASSERT_EQ(inbox.chat().size(), 2u);
  EXPECT_EQ(inbox.chat()[0].at(), 100);
  ASSERT_TRUE(inbox.Take(refusal("You need a Pickaxe.", 111)).ok());
  EXPECT_EQ(inbox.chat().size(), 3u);

  protocol::World said;
  said.add_chat()->set_text("hello");
  ASSERT_TRUE(inbox.Take(said.SerializeAsString()).ok());
  ASSERT_TRUE(inbox.Take(said.SerializeAsString()).ok());
  EXPECT_EQ(inbox.chat().size(), 5u);
  ASSERT_TRUE(inbox.Take(refusal("You need a Pickaxe.", 112)).ok());
  EXPECT_EQ(inbox.chat().size(), 6u);
}

TEST(Inbox, RefusesWhatIsntAMessage) {
  Inbox inbox;
  EXPECT_FALSE(inbox.Take(std::string("\xff\xff\xff\xff", 4)).ok());
  EXPECT_TRUE(inbox.Take("").ok());
}

}  // namespace
}  // namespace nanommo
