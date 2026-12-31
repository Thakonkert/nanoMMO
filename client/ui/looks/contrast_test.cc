#include <algorithm>
#include <cmath>
#include <ios>

#include <imgui.h>
#include "gtest/gtest.h"

#include "client/ui/looks/carve.h"
#include "client/ui/looks/dark.h"
#include "client/ui/looks/grounds.h"
#include "client/ui/theme.h"

namespace {

using nanommo::looks::Readable;

constexpr double kSmallText = 4.5;
constexpr double kSmallTextOfAAA = 7.0;

double Linear(ImU32 color, int shift) {
  const double part = ((color >> shift) & 0xFFu) / 255.0;
  return part <= 0.04045 ? part / 12.92 : std::pow((part + 0.055) / 1.055, 2.4);
}

double Luminance(ImU32 color) {
  return 0.2126 * Linear(color, IM_COL32_R_SHIFT) +
         0.7152 * Linear(color, IM_COL32_G_SHIFT) +
         0.0722 * Linear(color, IM_COL32_B_SHIFT);
}

double Contrast(ImU32 a, ImU32 b) {
  const double one = Luminance(a) + 0.05;
  const double other = Luminance(b) + 0.05;
  return std::max(one, other) / std::min(one, other);
}

class ContrastTest : public testing::Test {
 protected:
  ContrastTest() : context_(ImGui::CreateContext()) {}
  ~ContrastTest() override { ImGui::DestroyContext(context_); }

 private:
  ImGuiContext* context_;
};

TEST(Contrast, ComesFromTheFormulaOfWcag) {
  EXPECT_NEAR(Contrast(IM_COL32_WHITE, IM_COL32_BLACK), 21.0, 0.01);
  EXPECT_NEAR(Contrast(IM_COL32(118, 118, 118, 255), IM_COL32_WHITE), 4.54,
              0.01);
}

TEST_F(ContrastTest, IsEnoughForSmallText) {
  namespace looks = nanommo::looks;
  for (const ImU32 ink : {looks::kChalk, looks::kAsh, looks::kDust,
                          looks::kVermilion, looks::kOchre}) {
    EXPECT_GE(Contrast(ink, looks::kSoot), kSmallText) << std::hex << ink;
  }
  for (const ImU32 ink : {looks::kChalk, looks::kAsh, looks::kDust}) {
    EXPECT_GE(Contrast(ink, looks::kPeat), kSmallText) << std::hex << ink;
  }
  EXPECT_GE(Contrast(looks::kChalk, looks::kBlood), kSmallText);
  EXPECT_GE(Contrast(looks::kChalk, looks::kFreshBlood), kSmallText);
}

TEST_F(ContrastTest, IsEnoughForTheTextColorsOfTheWindows) {
  namespace colors = nanommo::colors;
  namespace looks = nanommo::looks;
  for (const ImU32 ink :
       {colors::kEmber, colors::kFlame, colors::kGold, colors::kGoldLight,
        colors::kGoldDark, colors::kBrass, colors::kPaper, colors::kMuted,
        colors::kFaint, colors::kHealth, colors::kGood, colors::kPin}) {
    EXPECT_GE(Contrast(looks::InkFor(ink, looks::Ground::kSlab), looks::kSoot),
              kSmallText)
        << std::hex << ink;
  }
}

TEST_F(ContrastTest, GrowsWithTheSetting) {
  namespace looks = nanommo::looks;
  EXPECT_EQ(Readable(looks::kDust), looks::kDust);
  looks::SetMoreContrast(true);
  for (const ImU32 ink : {looks::kChalk, looks::kAsh, looks::kDust,
                          looks::kVermilion, looks::kOchre}) {
    EXPECT_GE(Contrast(Readable(ink), looks::kSoot), kSmallTextOfAAA)
        << std::hex << ink;
    EXPECT_EQ(Readable(Readable(ink)), Readable(ink));
  }
  EXPECT_EQ(Readable(nanommo::Faded(looks::kDust, 0.5f)),
            nanommo::Faded(looks::kAsh, 0.5f));
}

}  // namespace
