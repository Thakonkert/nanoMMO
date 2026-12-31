#include "client/ui/looks/palette.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <ios>
#include <vector>

#include <imgui.h>
#include "gtest/gtest.h"

#include "client/ui/looks/carve.h"
#include "client/ui/looks/dark.h"

namespace {

namespace looks = nanommo::looks;

using looks::ColorSet;
using Part = std::array<double, 3>;
using Matrix = std::array<Part, 3>;

constexpr double kApart = 20.0;

constexpr Matrix kFullSight = {{{1, 0, 0}, {0, 1, 0}, {0, 0, 1}}};
constexpr Matrix kProtanopia = {{{0.152286, 1.052583, -0.204868},
                                 {0.114503, 0.786281, 0.099216},
                                 {-0.003882, -0.048116, 1.051998}}};
constexpr Matrix kDeuteranopia = {{{0.367322, 0.860646, -0.227968},
                                   {0.280085, 0.672501, 0.047413},
                                   {-0.011820, 0.042940, 0.968881}}};
constexpr Matrix kTritanopia = {{{1.255528, -0.076749, -0.178779},
                                 {-0.078411, 0.930809, 0.147602},
                                 {0.004733, 0.691367, 0.303900}}};

double Linear(ImU32 color, int shift) {
  const double part = ((color >> shift) & 0xFFu) / 255.0;
  return part <= 0.04045 ? part / 12.92 : std::pow((part + 0.055) / 1.055, 2.4);
}

Part Times(const Matrix& matrix, const Part& part) {
  Part out{};
  for (std::size_t i = 0; i < 3; ++i) {
    out[i] = matrix[i][0] * part[0] + matrix[i][1] * part[1] +
             matrix[i][2] * part[2];
  }
  return out;
}

Part Lab(ImU32 color, const Matrix& sight) {
  constexpr Matrix kToXyz = {{{0.4339, 0.3762, 0.1899},
                              {0.2126, 0.7152, 0.0722},
                              {0.0177, 0.1095, 0.8729}}};
  Part seen = Times(
      sight, {Linear(color, IM_COL32_R_SHIFT), Linear(color, IM_COL32_G_SHIFT),
              Linear(color, IM_COL32_B_SHIFT)});
  for (double& part : seen) {
    part = std::clamp(part, 0.0, 1.0);
  }
  Part root = Times(kToXyz, seen);
  for (double& part : root) {
    part = part > 0.008856 ? std::cbrt(part) : 7.787 * part + 16.0 / 116.0;
  }
  return {116.0 * root[1] - 16.0, 500.0 * (root[0] - root[1]),
          200.0 * (root[1] - root[2])};
}

double Difference(ImU32 one, ImU32 other, const Matrix& sight) {
  const Part a = Lab(one, sight);
  const Part b = Lab(other, sight);
  return std::hypot(a[0] - b[0], a[1] - b[1], a[2] - b[2]);
}

double Contrast(ImU32 a, ImU32 b) {
  const auto light = [](ImU32 color) {
    return 0.05 + 0.2126 * Linear(color, IM_COL32_R_SHIFT) +
           0.7152 * Linear(color, IM_COL32_G_SHIFT) +
           0.0722 * Linear(color, IM_COL32_B_SHIFT);
  };
  return std::max(light(a), light(b)) / std::min(light(a), light(b));
}

struct Group {
  const char* name;
  std::vector<ImU32> colors;
};

std::vector<Group> Groups() {
  using looks::InSet;
  return {{"names",
           {looks::kOchre, looks::kBone, InSet(looks::kOurSide),
            InSet(looks::kTheirSide), InSet(looks::kMonsterName),
            InSet(looks::kNpcName)}},
          {"numbers", {InSet(looks::kHurt), InSet(looks::kHealed)}},
          {"lines",
           {looks::kChalk, InSet(looks::kGuildSays), InSet(looks::kWhispered),
            InSet(looks::kRefused)}}};
}

class PaletteTest : public testing::Test {
 protected:
  PaletteTest() : context_(ImGui::CreateContext()) {}
  ~PaletteTest() override { ImGui::DestroyContext(context_); }

  static void ExpectApart(ColorSet set, const std::vector<Matrix>& sights) {
    looks::SetColors(set);
    for (const auto& [name, colors] : Groups()) {
      for (std::size_t i = 0; i < colors.size(); ++i) {
        EXPECT_GE(Contrast(colors[i], looks::kInk), 4.5) << name << " " << i;
        for (std::size_t j = i + 1; j < colors.size(); ++j) {
          for (const Matrix& sight : sights) {
            EXPECT_GE(Difference(colors[i], colors[j], sight), kApart)
                << name << " " << i << " and " << j;
          }
        }
      }
    }
  }

 private:
  ImGuiContext* context_;
};

TEST_F(PaletteTest, MeasuresBlackAndWhiteAHundredApart) {
  for (const Matrix& sight :
       {kFullSight, kProtanopia, kDeuteranopia, kTritanopia}) {
    EXPECT_NEAR(Difference(IM_COL32_BLACK, IM_COL32_WHITE, sight), 100.0, 0.5);
  }
  EXPECT_LT(Difference(looks::kTheirSide, looks::kMonsterName, kProtanopia),
            10.0);
}

TEST_F(PaletteTest, KeepsColorsApartWithoutRedOrGreen) {
  ExpectApart(ColorSet::kRedGreen, {kFullSight, kProtanopia, kDeuteranopia});
}

TEST_F(PaletteTest, KeepsColorsApartWithoutBlue) {
  ExpectApart(ColorSet::kBlueYellow, {kFullSight, kTritanopia});
}

TEST_F(PaletteTest, LeavesOtherColorsAndTheAlpha) {
  EXPECT_EQ(looks::InSet(looks::kHealed), looks::kHealed);
  looks::SetColors(ColorSet::kRedGreen);
  EXPECT_EQ(looks::InSet(looks::kOchre), looks::kOchre);
  EXPECT_EQ(looks::InSet(IM_COL32(150, 206, 104, 90)),
            IM_COL32(120, 176, 255, 90));
}

}  // namespace
