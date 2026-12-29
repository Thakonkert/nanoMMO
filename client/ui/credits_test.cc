#include "client/ui/credits.h"

#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "absl/strings/match.h"
#include "absl/strings/str_split.h"
#include "absl/strings/string_view.h"
#include "absl/strings/strip.h"
#include "gtest/gtest.h"

namespace {

TEST(Credits, NamesTheContributorsOfTheReadme) {
  std::ifstream file(NANOMMO_README);
  ASSERT_TRUE(file.is_open()) << NANOMMO_README;
  const std::string readme{std::istreambuf_iterator<char>(file), {}};
  std::vector<std::string> named;
  bool listed = false;
  for (absl::string_view line : absl::StrSplit(readme, '\n')) {
    if (absl::ConsumePrefix(&line, "#")) {
      listed = absl::StrContains(line, "Contributors");
    } else if (listed && absl::ConsumePrefix(&line, "- [")) {
      named.emplace_back(line.substr(0, line.find(']')));
    }
  }
  const auto people = nanommo::Contributors();
  EXPECT_EQ(named, std::vector<std::string>(people.begin(), people.end()));
}

}  // namespace
