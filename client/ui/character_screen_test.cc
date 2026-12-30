#include "client/ui/character_screen.h"

#include <vector>

#include <imgui.h>
#include "gtest/gtest.h"

#include "client/ui/game_menu.h"
#include "client/ui/theme.h"

namespace {
using nanommo::FigureFit;
using nanommo::FitFigure;
using nanommo::MenuPage;

class CharacterScreen : public testing::Test {
 protected:
  CharacterScreen() : context_(ImGui::CreateContext()) {
    nanommo::ApplyTheme(1.0f);
  }
  ~CharacterScreen() override { ImGui::DestroyContext(context_); }

  ImGuiContext* context_;
};
}  // namespace

TEST_F(CharacterScreen, FitsTheFigureBetweenTheNumbersAndTheGear) {
  const MenuPage page{.min = {250.0f, 84.0f}, .max = {1824.0f, 952.0f}};
  const FigureFit fit = FitFigure(page);
  EXPECT_FLOAT_EQ(fit.tall, page.tall());
  EXPECT_GT(fit.middle - fit.tall * 0.26f, page.min.x + 440.0f);
  EXPECT_LT(fit.middle + fit.tall * 0.26f, page.max.x - 500.0f);
}

TEST_F(CharacterScreen, KeepsTheFigureLargeAndWholeOnAnySize) {
  for (const ImVec2 size : std::vector<ImVec2>{{900.0f, 500.0f},
                                               {1100.0f, 900.0f},
                                               {1300.0f, 640.0f},
                                               {2300.0f, 1100.0f}}) {
    const MenuPage page{.min = {150.0f, 84.0f},
                        .max = {150.0f + size.x, 84.0f + size.y}};
    const FigureFit fit = FitFigure(page);
    EXPECT_GE(fit.tall, 0.7f * page.tall()) << size.x;
    EXPECT_GE(fit.foot - fit.tall, page.min.y) << size.x;
    EXPECT_LE(fit.middle + fit.wide / 2.0f, page.max.x - 499.0f) << size.x;
  }
}
