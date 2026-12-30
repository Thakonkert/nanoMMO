#include "client/sound/recordings.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>  // NOLINT(build/c++17)
#include <map>
#include <set>
#include <string>

#include "absl/strings/str_cat.h"
#include "gtest/gtest.h"

#include "client/sound/audio.h"
#include "client/sound/synth.h"
#include "common/content/content.h"

namespace {

using nanommo::Recording;
using nanommo::Samples;
using nanommo::Stereo;

const nanommo::Content& Data() {
  static const nanommo::Content content =
      nanommo::ReadContent(NANOMMO_CONTENT).value();
  return content;
}

const std::map<uint32_t, Recording>& Recordings() {
  static const std::map<uint32_t, Recording> recordings =
      nanommo::SkillRecordings(Data().skills);
  return recordings;
}

const Recording& Named(const std::string& name) {
  for (const auto& [id, recording] : Recordings()) {
    if (Data().skills.by_id.at(id).name() == name) {
      return recording;
    }
  }
  static const Recording none;
  ADD_FAILURE() << "no recording of " << name;
  return none;
}

float LoudestBetween(const Samples& samples, float from, float to) {
  float loudest = 0.0f;
  for (int i = nanommo::SamplesIn(from);
       i < nanommo::SamplesIn(to) && i < std::ssize(samples); ++i) {
    loudest = std::max(loudest, std::abs(samples[static_cast<std::size_t>(i)]));
  }
  return loudest;
}

TEST(Recordings, NamesAFileAfterItsSkill) {
  EXPECT_EQ(nanommo::FileNameOf("Heart of Stone"), "heart-of-stone");
  EXPECT_EQ(nanommo::FileNameOf("Hunter's Mark"), "hunters-mark");
}

TEST(Recordings, CoversEachSkillOfAPlayerButTheBasicAttack) {
  for (const uint32_t id : {1u, 2u, 8u, 14u, 43u, 49u}) {
    EXPECT_TRUE(Recordings().contains(id)) << id;
  }
  EXPECT_FALSE(Recordings().contains(Data().skills.attack));
}

TEST(Recordings, HasASkillForEachFile) {
  std::set<std::string> used;
  for (const auto& [id, recording] : Recordings()) {
    used.insert(std::filesystem::path(recording.cast).filename().string());
    if (!recording.hits.empty()) {
      used.insert(std::filesystem::path(recording.hits).filename().string());
    }
  }

  std::set<std::string> files;
  for (const auto& entry : std::filesystem::directory_iterator(
           absl::StrCat(nanommo::SoundsFolder(), "/skills"))) {
    files.insert(entry.path().filename().string());
  }

  EXPECT_EQ(files, used);
}

TEST(Recordings, DecodesEachFileToAnAudibleSoundOfAFewSeconds) {
  for (const auto& [id, recording] : Recordings()) {
    const Stereo cast = nanommo::CastOf(recording);
    EXPECT_GT(nanommo::Peak(cast.left), 0.1f) << recording.cast;
    EXPECT_GT(nanommo::Peak(cast.right), 0.1f) << recording.cast;
    EXPECT_LE(nanommo::Peak(cast.left), 1.0f) << recording.cast;
    EXPECT_LT(std::ssize(cast.left), nanommo::SamplesIn(6.0f))
        << recording.cast;
  }
}

TEST(Recordings, StartsAHitAtItsBlow) {
  for (const auto& [id, recording] : Recordings()) {
    if (recording.hits.empty()) {
      continue;
    }
    const Stereo hit = nanommo::HitOf(recording, 0);
    EXPECT_GT(LoudestBetween(hit.left, 0.0f, 0.06f) +
                  LoudestBetween(hit.right, 0.0f, 0.06f),
              0.1f)
        << recording.hits;
  }
}

TEST(Recordings, EndsAHitAtTheNextOne) {
  const Recording& woodpecker = Named("Woodpecker");
  ASSERT_GT(woodpecker.beats.size(), 1u);

  const Stereo first = nanommo::HitOf(woodpecker, 0);

  EXPECT_EQ(std::ssize(first.left),
            nanommo::SamplesIn(woodpecker.beats[1]) -
                nanommo::SamplesIn(woodpecker.beats[0]));
  EXPECT_FLOAT_EQ(first.left.back(), 0.0f);
}

TEST(Recordings, IsSilentPastTheLastHitAndWithoutAFile) {
  const Recording& kick = Named("Kick");

  EXPECT_TRUE(
      nanommo::HitOf(kick, static_cast<int>(kick.beats.size())).left.empty());
  EXPECT_TRUE(nanommo::CastOf({.cast = "not-there.ogg"}).left.empty());
}

}  // namespace
