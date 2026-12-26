#include "client/ui/graphics_rows.h"

#include <vector>

#include "gtest/gtest.h"

#include "client/render/graphics.h"

namespace nanommo {
namespace {

TEST(GraphicsRows, ShowWhatIsSetAndTakeAChoiceAsThePlayers) {
  GraphicsSettings graphics{.quality = Quality::kLow,
                            .resolution = 0.6f,
                            .frame_rate = 30,
                            .by = GraphicsSettings::By::kClient};
  EXPECT_EQ(Summary(graphics), "Low, 60%, 30 fps");

  const std::vector<GraphicsRow> rows = GraphicsRows(graphics);
  ChooseGraphics(graphics, rows[1], rows[1].chosen);
  EXPECT_EQ(graphics.by, GraphicsSettings::By::kClient);
  ChooseGraphics(graphics, rows[0], 1);
  ChooseGraphics(graphics, rows[1], 5);
  ChooseGraphics(graphics, rows[2], 1);
  EXPECT_EQ(graphics.by, GraphicsSettings::By::kPlayer);
  EXPECT_EQ(Summary(graphics), "Medium, 100%, 60 fps");
  EXPECT_EQ(graphics.quality, Quality::kMedium);
}

}  // namespace
}  // namespace nanommo
