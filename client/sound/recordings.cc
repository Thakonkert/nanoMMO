#include "client/sound/recordings.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "absl/strings/ascii.h"
#include "absl/strings/str_cat.h"
#include "absl/strings/str_replace.h"

#include "client/platform/files.h"
#include "client/sound/audio.h"
#include "client/sound/strikes.h"

namespace nanommo {

namespace {

Stereo Read(const std::string& path) {
  std::optional<std::pair<Samples, Samples>> both = LoadStereo(path);
  return both ? Stereo{.left = std::move(both->first),
                       .right = std::move(both->second)}
              : Stereo{};
}

// Cuts [from, until), with a fade ahead of the end.
void Cut(Samples& samples, std::size_t from, std::size_t until) {
  constexpr float kFade = 0.01f;
  until = std::min(until, samples.size());
  from = std::min(from, until);
  samples = Samples(samples.begin() + static_cast<std::ptrdiff_t>(from),
                    samples.begin() + static_cast<std::ptrdiff_t>(until));
  const std::size_t fade =
      std::min(static_cast<std::size_t>(SamplesIn(kFade)), samples.size());
  for (std::size_t i = 0; i < fade; ++i) {
    samples[samples.size() - 1 - i] *=
        static_cast<float>(i) / static_cast<float>(fade);
  }
}

}  // namespace

std::string FileNameOf(const std::string& skill) {
  return absl::StrReplaceAll(absl::AsciiStrToLower(skill),
                             {{" ", "-"}, {"'", ""}});
}

std::map<uint32_t, Recording> SkillRecordings(const SkillTable& skills) {
  std::map<uint32_t, Recording> recordings;
  for (const auto& [id, skill] : skills.by_id) {
    const std::string path =
        absl::StrCat(SoundsFolder(), "/skills/", FileNameOf(skill.name()));
    Recording recording = {.cast = absl::StrCat(path, ".ogg"),
                           .hits = absl::StrCat(path, "-hits.ogg"),
                           .beats = BeatTimes(skill)};
    if (!Readable(recording.cast)) {
      continue;
    }
    if (!Readable(recording.hits)) {
      recording.hits.clear();
    }
    recordings[id] = std::move(recording);
  }
  return recordings;
}

Stereo CastOf(const Recording& recording) { return Read(recording.cast); }

Stereo HitOf(const Recording& recording, int beat) {
  const auto at = static_cast<std::size_t>(beat);
  if (recording.hits.empty() || at >= recording.beats.size()) {
    return {};
  }
  Stereo sound = Read(recording.hits);
  const auto from = static_cast<std::size_t>(SamplesIn(recording.beats[at]));
  const std::size_t until =
      at + 1 < recording.beats.size()
          ? static_cast<std::size_t>(SamplesIn(recording.beats[at + 1]))
          : sound.left.size();
  Cut(sound.left, from, until);
  Cut(sound.right, from, until);
  return sound;
}

}  // namespace nanommo
