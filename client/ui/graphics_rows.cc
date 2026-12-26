#include "client/ui/graphics_rows.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <string>
#include <utility>
#include <vector>

#include "absl/strings/str_cat.h"
#include "absl/strings/str_join.h"
#include "absl/strings/substitute.h"

#include "client/i18n/translations.h"

namespace nanommo {

namespace {

template <typename Choices, typename Choice>
int IndexOf(const Choices& choices, Choice chosen) {
  const auto found = std::ranges::find(choices, chosen);
  return found != choices.end()
             ? static_cast<int>(std::distance(choices.begin(), found))
             : static_cast<int>(choices.size()) - 1;
}

}  // namespace

std::vector<GraphicsRow> GraphicsRows(const GraphicsSettings& graphics) {
  std::vector<GraphicsRow> rows;
  rows.push_back({.name = N_("Quality"),
                  .choices = {Tr("Low"), Tr("Medium"), Tr("High")},
                  .chosen = static_cast<int>(graphics.quality),
                  .choose = [](GraphicsSettings& into, int chosen) {
                    into.quality = static_cast<Quality>(chosen);
                  }});
  GraphicsRow resolution{
      .name = N_("Resolution"),
      .chosen = IndexOf(kResolutions, graphics.resolution),
      .choose = [](GraphicsSettings& into, int chosen) {
        into.resolution = kResolutions.at(static_cast<std::size_t>(chosen));
      }};
  for (const float share : kResolutions) {
    resolution.choices.push_back(
        absl::StrCat(std::lround(share * 100.0f), "%"));
  }
  rows.push_back(std::move(resolution));
  GraphicsRow rate{.name = N_("Frame rate"),
                   .chosen = IndexOf(kFrameRates, graphics.frame_rate),
                   .choose = [](GraphicsSettings& into, int chosen) {
                     into.frame_rate =
                         kFrameRates.at(static_cast<std::size_t>(chosen));
                   }};
  for (const int most : kFrameRates) {
    // Translators: Frames per second.
    rate.choices.push_back(absl::Substitute(Tr("$0 fps"), most));
  }
  rows.push_back(std::move(rate));
  return rows;
}

void ChooseGraphics(GraphicsSettings& graphics, const GraphicsRow& row,
                    int chosen) {
  if (chosen == row.chosen) {
    return;
  }
  row.choose(graphics, chosen);
  graphics.by = GraphicsSettings::By::kPlayer;
}

std::string GraphicsNote(const GraphicsSettings& graphics) {
  return graphics.by == GraphicsSettings::By::kPlayer
             ? Tr("These stay as you chose them.")
             : Tr("Picked for this device. They go down when the game runs "
                  "slowly, until you choose.");
}

std::string Summary(const GraphicsSettings& graphics) {
  std::vector<std::string> chosen;
  for (const GraphicsRow& row : GraphicsRows(graphics)) {
    chosen.push_back(row.choices.at(static_cast<std::size_t>(row.chosen)));
  }
  return absl::StrJoin(chosen, ", ");
}

}  // namespace nanommo
