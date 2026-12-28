#include "machine-learning/policy.h"

#include <filesystem>  // NOLINT(build/c++17)
#include <fstream>
#include <stdexcept>
#include <string>

#include "gtest/gtest.h"

namespace nanommo {
namespace {

constexpr char kSpidersPolicy[] = NANOMMO_RL_FOLDER "/spider/policy.json";

std::filesystem::path CopyOfTheSpiders(const std::string& name) {
  const std::filesystem::path copy =
      std::filesystem::path(testing::TempDir()) / name;
  std::filesystem::copy_file(kSpidersPolicy, copy,
                             std::filesystem::copy_options::overwrite_existing);
  return copy;
}

TEST(LoadPolicyTest, AFileWithoutACreatureIsTheSpiders) {
  EXPECT_EQ(LoadPolicy(kSpidersPolicy).creature, &Spider());
}

TEST(LoadPolicyTest, KeepsTheNameThatWasAdded) {
  const auto path = CopyOfTheSpiders("named.json");
  NameCreature(path, Spider());
  EXPECT_EQ(LoadPolicy(path).creature, &Spider());
}

TEST(LoadPolicyTest, RefusesThePolicyOfAnotherBody) {
  const auto path = CopyOfTheSpiders("wrong.json");
  NameCreature(path, BoneHound());
  EXPECT_THROW(LoadPolicy(path), std::runtime_error);
}

TEST(LoadPolicyTest, RefusesAFileThatIsMissing) {
  EXPECT_THROW(LoadPolicy("no such file.json"), std::runtime_error);
}

}  // namespace
}  // namespace nanommo
