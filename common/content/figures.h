#ifndef NANOMMO_COMMON_CONTENT_FIGURES_H_
#define NANOMMO_COMMON_CONTENT_FIGURES_H_

#include <compare>
#include <cstdint>
#include <optional>
#include <string_view>
#include <vector>

#include "absl/status/status.h"
#include "absl/status/statusor.h"
#include "google/protobuf/repeated_ptr_field.h"

#include "common/content/figures.pb.h"

namespace nanommo {

absl::Status CheckPart(const figures::Part& part);

absl::StatusOr<figures::Figures> ParseFigures(std::string_view text);

/// Appearance of a player without equipment. Derived from the id, which gives
/// the same result on all clients.
struct Features {
  /// 0xRRGGBBAA.
  uint32_t skin = 0xFFFFFFFF;
  uint32_t hair_color = 0xFFFFFFFF;
  /// Index into Figures.hairs, or -1 if there are none.
  int hair = -1;
  /// Index into Rig.builds. nullopt picks one by the player's id.
  std::optional<uint32_t> build;
  /// 0xRRGGBBAA. nullopt picks one by the player's id.
  std::optional<uint32_t> shirt;
  /// Indexes into Figures.eyes, Figures.eye_lines and Figures.mouths, past the
  /// end too. See FaceOf.
  std::optional<uint32_t> eyes;
  std::optional<uint32_t> eye_lines;
  std::optional<uint32_t> mouth;
};
Features FeaturesOf(const figures::Figures& figures, uint32_t id);

/// Indexes into Figures.eyes, Figures.eye_lines and Figures.mouths, or -1 where
/// there are none.
struct FacePick {
  int eyes = -1;
  int lines = -1;
  int mouth = -1;

  auto operator<=>(const FacePick&) const = default;
};

/// The id picks what the features leave open, evenly among all faces.
FacePick FaceOf(const figures::Figures& figures, const Features& features,
                uint32_t id);

/// Adds the right-hand copy after each mirrored part.
std::vector<figures::Part> Unfold(
    const google::protobuf::RepeatedPtrField<figures::Part>& parts);

}  // namespace nanommo

#endif  // NANOMMO_COMMON_CONTENT_FIGURES_H_
