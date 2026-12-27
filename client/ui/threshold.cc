#include "client/ui/threshold.h"

#include <cstdint>
#include <optional>
#include <string>

#include "client/i18n/names.h"
#include "client/i18n/translations.h"
#include "client/ui/key_prompt.h"

namespace nanommo {

std::optional<uint32_t> Threshold::Update(float seconds, int land, Place at,
                                          bool dead) {
  if (dead || land != land_) {
    *this = {};
    land_ = land;
  }
  if (dead) {
    return std::nullopt;
  }
  const Gate* gate = GateInReach(land, at.x, at.z);
  offer_ = gate != nullptr ? std::optional<int>(gate->to) : std::nullopt;
  if (!taken_) {
    if (wanted_ && wanted_ == offer_) {
      Ask(*gate);
    }
    return std::nullopt;
  }
  const bool waited = *taken_ >= kTaking;
  *taken_ += seconds;
  if (*taken_ >= kTaking + kPatience) {
    taken_.reset();
  }
  return !waited && (!taken_ || *taken_ >= kTaking)
             ? std::optional<uint32_t>(static_cast<uint32_t>(to_))
             : std::nullopt;
}

std::optional<int> Threshold::Offered() const {
  return taken_ ? std::nullopt : offer_;
}

void Threshold::Ask(const Gate& gate) {
  if (taken_) {
    return;
  }
  if (offer_ != gate.to) {
    wanted_ = gate.to;
    return;
  }
  wanted_.reset();
  to_ = gate.to;
  taken_ = 0.0f;
}

bool DrawPrompt(const Land& to, bool opens, Vector2 under, bool touch) {
  // Translators: On a gate, followed by the land behind it, as "The Ashlands".
  const std::string verb = opens ? Tr("Travel to") : Tr("Opens once you reach");
  return DrawKeyPrompt("Gate", verb, LandTitle(to), under, touch);
}

}  // namespace nanommo
