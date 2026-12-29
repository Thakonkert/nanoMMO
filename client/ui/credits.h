#ifndef NANOMMO_CLIENT_UI_CREDITS_H_
#define NANOMMO_CLIENT_UI_CREDITS_H_

#include <span>

namespace nanommo {

inline constexpr char kRepository[] = "https://github.com/nanoMMO/nanoMMO";
inline constexpr char kWebsite[] = "https://nanommo.github.io";
inline constexpr char kDiscord[] = "https://nanommo.github.io/discord";

/// Their names on GitHub, as under "Contributors" in README.md.
std::span<const char* const> Contributors();

}  // namespace nanommo

#endif  // NANOMMO_CLIENT_UI_CREDITS_H_
