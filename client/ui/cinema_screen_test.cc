#include "client/ui/cinema_screen.h"

#include <optional>

#include <imgui.h>
#include "gtest/gtest.h"

#include "client/cinematics/reel.h"
#include "client/ui/theme.h"
#include "common/content/cinematics.h"

namespace nanommo {
namespace {

using Choice = CinemaScreen::Choice;

constexpr float kFrame = 1.0f / 60.0f;
constexpr ImVec2 kSize{1280.0f, 720.0f};

class Screen {
 public:
  Screen() {
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.DisplaySize = kSize;
    io.IniFilename = nullptr;
    io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
    LoadFonts(FontFolder());
    reel_.Start(ParseCinematics(R"pb(
                  cinematics {
                    id: 1
                    name: "Dawn"
                    land: "Meadows"
                    done: 1
                    shots {
                      orbit { radius: 5 up: 2 to: 90 }
                      lines {
                        who: "Healer"
                        text: "It let go of her by morning, and left a line."
                      }
                    }
                  }
                )pb")
                    ->at(1));
    for (float time = 0.0f; time < 2.0f; time += kFrame) {
      reel_.Advance(kFrame);
    }
  }
  ~Screen() { ImGui::DestroyContext(); }
  Screen(const Screen&) = delete;
  Screen& operator=(const Screen&) = delete;

  Choice Click(ImVec2 at, bool touch = false) {
    Frame(at, false, touch);
    Frame(at, false, touch);
    const Choice pressed = Frame(at, true, touch);
    const Choice released = Frame(at, false, touch);
    return pressed != Choice::kNothing ? pressed : released;
  }

  Choice Frame(ImVec2 mouse, bool down, bool touch) {
    ImGuiIO& io = ImGui::GetIO();
    io.DeltaTime = kFrame;
    io.AddMousePosEvent(mouse.x, mouse.y);
    io.AddMouseButtonEvent(ImGuiMouseButton_Left, down);
    ImGui::NewFrame();
    const Choice choice = screen_.Build(reel_, kFrame, touch);
    letters_ = ImGui::GetForegroundDrawList()->VtxBuffer.Size;
    ImGui::Render();
    return choice;
  }

  Reel& reel() { return reel_; }
  int drawn() const { return letters_; }

 private:
  Reel reel_;
  CinemaScreen screen_;
  int letters_ = 0;
};

std::optional<ImVec2> SkipAt(Screen& screen, bool touch) {
  for (float x = kSize.x - 10.0f; x > kSize.x / 2; x -= 6.0f) {
    const ImVec2 at{x, CinemaScreen::kBar * kSize.y / 2};
    if (screen.Click(at, touch) == Choice::kSkip) {
      return at;
    }
  }
  return std::nullopt;
}

TEST(CinemaScreenTest, CutsBetweenTheLettersOfUtf8) {
  EXPECT_EQ(Letters("pași", 4), "pași");
  EXPECT_EQ(Letters("pași", 3), "paș");
  EXPECT_EQ(Letters("pași", 2), "pa");
  EXPECT_EQ(Letters("pași", 0), "");
  EXPECT_EQ(Letters("", 5), "");
}

TEST(CinemaScreenTest, AClickOnThePictureIsForTheNextLine) {
  Screen screen;
  EXPECT_EQ(screen.Click({640.0f, 360.0f}), Choice::kNext);
  EXPECT_EQ(screen.Click({640.0f, 360.0f}, true), Choice::kNext);
}

TEST(CinemaScreenTest, HasASkipInTheTopRightCorner) {
  Screen screen;
  EXPECT_TRUE(SkipAt(screen, false).has_value());
  EXPECT_TRUE(SkipAt(screen, true).has_value());
}

TEST(CinemaScreenTest, DrawsMoreAsTheLineIsTyped) {
  Screen screen;
  screen.Frame({5.0f, 5.0f}, false, false);
  const int before = screen.drawn();
  screen.reel().Next();
  screen.Frame({5.0f, 5.0f}, false, false);
  EXPECT_GT(screen.drawn(), before);
}

TEST(CinemaScreenTest, TakesNoClicksOnTheWayBack) {
  Screen screen;
  screen.reel().Skip();
  for (float time = 0.0f; time < Reel::kCloses + 0.1f; time += kFrame) {
    screen.reel().Advance(kFrame);
  }
  ASSERT_EQ(screen.reel().phase(), Reel::Phase::kReturning);
  EXPECT_EQ(screen.Click({640.0f, 360.0f}), Choice::kNothing);
  screen.reel().Stop();
  EXPECT_EQ(screen.Click({640.0f, 360.0f}), Choice::kNothing);
  EXPECT_EQ(screen.drawn(), 0);
}

}  // namespace
}  // namespace nanommo
