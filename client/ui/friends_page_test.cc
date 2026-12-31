#include "client/ui/friends_page.h"

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include <imgui.h>
#include "gtest/gtest.h"

#include "client/ui/theme.h"

namespace {

nanommo::protocol::Friends Listed() {
  nanommo::protocol::Friends friends;
  uint32_t id = 0;
  for (const auto& [name, online] :
       {std::pair{"Ada", false}, {"Bo", true}, {"Cy", false}, {"Di", true}}) {
    nanommo::protocol::Friend& listed = *friends.add_friends();
    listed.set_id(++id);
    listed.set_name(name);
    listed.set_level(id);
    listed.set_online(online);
  }
  return friends;
}

class FriendsPageTest : public ::testing::Test {
 protected:
  void SetUp() override {
    context_ = ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.DisplaySize = {1280.0f, 720.0f};
    io.IniFilename = nullptr;
    io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
    nanommo::LoadFonts(nanommo::FontFolder());
    nanommo::ApplyTheme(1.0f);
  }

  void TearDown() override { ImGui::DestroyContext(context_); }

  nanommo::FriendsPage::Choice Frame(float seconds, bool shows = true) {
    ImGui::GetIO().DeltaTime = seconds;
    ImGui::NewFrame();
    nanommo::FriendsPage::Choice choice;
    ImGui::SetNextWindowPos({0.0f, 0.0f});
    ImGui::SetNextWindowSize({1280.0f, 720.0f});
    ImGui::Begin("page", nullptr, ImGuiWindowFlags_NoDecoration);
    if (shows) {
      choice = page_.Build({.min = {300.0f, 100.0f}, .max = {1180.0f, 600.0f}},
                           friends_, {});
    }
    ImGui::End();
    ImGui::Render();
    return choice;
  }

  static bool Looks(const nanommo::FriendsPage::Choice& choice) {
    return choice.action && choice.action->look();
  }

  ImGuiContext* context_ = nullptr;
  nanommo::protocol::Friends friends_ = Listed();
  nanommo::FriendsPage page_;
};

}  // namespace

TEST(Friends, ShowsThoseWhoPlayFirst) {
  const nanommo::protocol::Friends friends = Listed();
  std::vector<std::string> names;
  for (const nanommo::protocol::Friend* listed : nanommo::InOrder(friends)) {
    names.push_back(listed->name());
  }
  EXPECT_EQ(names, (std::vector<std::string>{"Bo", "Di", "Ada", "Cy"}));
}

TEST_F(FriendsPageTest, LooksAtTheListAsItOpensAndNowAndThen) {
  EXPECT_TRUE(Looks(Frame(0.1f)));
  int looks = 0;
  for (int i = 0; i < 250; ++i) {
    looks += Looks(Frame(0.1f)) ? 1 : 0;
  }
  EXPECT_EQ(looks, 2);
  Frame(0.1f, false);
  EXPECT_TRUE(Looks(Frame(0.1f)));
}

TEST_F(FriendsPageTest, ReturnsTheFriendWhoseRowIsClicked) {
  std::vector<std::string> clicked;
  Frame(0.1f);
  for (float y = 150.0f; y < 420.0f; y += 6.0f) {
    ImGuiIO& io = ImGui::GetIO();
    io.AddMousePosEvent(400.0f, y);
    Frame(0.1f);
    io.AddMouseButtonEvent(ImGuiMouseButton_Left, true);
    Frame(0.1f);
    io.AddMouseButtonEvent(ImGuiMouseButton_Left, false);
    const nanommo::protocol::Friend* person = Frame(0.1f).person;
    if (person != nullptr &&
        (clicked.empty() || clicked.back() != person->name())) {
      clicked.push_back(person->name());
    }
  }
  EXPECT_EQ(clicked, (std::vector<std::string>{"Bo", "Di", "Ada", "Cy"}));
}
