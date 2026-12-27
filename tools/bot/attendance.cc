#include "tools/bot/attendance.h"

#include <algorithm>
#include <string>
#include <string_view>
#include <vector>

namespace nanommo {

void Attendance::Read(const std::vector<std::string>& names) {
  for (auto& [name, missing] : missing_) {
    missing = std::min(missing + 1, kGone);
  }
  for (const std::string& name : names) {
    missing_[name] = 0;
  }
}

bool Attendance::In(std::string_view name) const {
  const auto found = missing_.find(name);
  return found != missing_.end() && found->second < kGone;
}

int Attendance::count() const {
  return static_cast<int>(std::ranges::count_if(
      missing_, [](const auto& entry) { return entry.second < kGone; }));
}

float FollowShareOf(float share, int most, int in) {
  return most > 0 && in > 0 ? std::min(share, static_cast<float>(most) /
                                                  static_cast<float>(in))
                            : share;
}

}  // namespace nanommo
