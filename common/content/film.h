#ifndef NANOMMO_COMMON_CONTENT_FILM_H_
#define NANOMMO_COMMON_CONTENT_FILM_H_

#include <string>
#include <string_view>

#include "absl/status/status.h"
#include "absl/status/statusor.h"

#include "common/content/film.pb.h"

namespace nanommo::cinema {

/// Seconds that a line stays on the screen, at 14 letters a second.
float ReadingTime(std::string_view text);

/// Sets the times of the lines and of the shot that the file leaves open. Fails
/// for lines that overlap or go on after the shot.
///
/// ```
///   |fade_in|      line      |   |      line      |     |fade_out|
///   0       0.4 s            0.4 s                0.6 s          seconds
/// ```
absl::Status SetTimes(Shot& shot);

/// Checks that the shot has a camera, and the figures that the camera needs.
absl::Status CheckCamera(const Shot& shot);

/// Reads a file of shots, for nanommo_cinema.
absl::StatusOr<Film> ReadFilm(const std::string& path);

}  // namespace nanommo::cinema

#endif  // NANOMMO_COMMON_CONTENT_FILM_H_
