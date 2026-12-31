#include <cstdint>
#include <iostream>
#include <memory>
#include <string_view>

#include <raylib.h>
#include "absl/status/statusor.h"
#include "absl/strings/numbers.h"

#include "client/figures/characters.h"
#include "client/platform/window.h"
#include "common/content/content.h"
#include "tools/bench/client/frames.h"
#include "tools/bench/client/lands.h"

int main(int argc, char* argv[]) {
  const bool lands = argc > 1 && std::string_view(argv[1]) == "lands";
  // Runs of each land, or frames of a land at a quality.
  int count = lands ? 5 : 480;
  uint32_t seed = 1;
  const int first = lands ? 2 : 1;
  if (argc > first + 2 ||
      (argc > first && (!absl::SimpleAtoi(argv[first], &count) || count < 1)) ||
      (argc > first + 1 && !absl::SimpleAtoi(argv[first + 1], &seed))) {
    std::cerr << "usage: nanommo_client_bench [frames] [seed]\n"
                 "       nanommo_client_bench lands [runs] [seed]\n";
    return 1;
  }
  const absl::StatusOr<std::unique_ptr<nanommo::Window>> window =
      nanommo::Window::Create("nanoMMO bench", 1280, 720,
                              nanommo::Window::Visibility::kHidden);
  if (!window.ok()) {
    std::cerr << "nanommo client bench: " << window.status() << "\n";
    return 1;
  }
  const absl::StatusOr<nanommo::Content> content =
      nanommo::ReadContent(nanommo::ContentFolder());
  if (!content.ok()) {
    std::cerr << "nanommo client bench: " << content.status() << "\n";
    return 1;
  }
  if (lands) {
    nanommo::MeasureLands(*content, seed, count);
  } else {
    nanommo::MeasureFrames(*content, seed, count);
  }
  return 0;
}
