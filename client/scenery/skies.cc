#include "client/scenery/skies.h"

#include <chrono>
#include <map>
#include <span>

#include "common/content/world.pb.h"
#include "common/terrain/lands.h"

namespace nanommo {

void Skies::Reset() {
  blend_.Reset();
  shares_.Reset();
  over_.clear();
}

void Skies::Update(int here, std::span<const LandShare> shares, Place at,
                   float seconds) {
  shares_.Update(shares, at, seconds);
  std::erase_if(over_, [&](const auto& entry) {
    return entry.first != here && shares_.Of(entry.first) <= 0.0f;
  });
  if (sent_) {
    blend_.Update(seconds, *sent_);
    over_[here].Update(seconds, *sent_);
    falling_ = blend_.falling();
    const int most = shares_.Most();
    const auto over = over_.find(most);
    const protocol::Sky& own =
        over != over_.end() ? over->second.falling() : protocol::Sky();
    falling_.set_weather(own.weather());
    falling_.set_strength(own.strength() * WeatherShare(shares_.Of(most)));
  }
  shown_ = sent_ ? falling_ : protocol::Sky();
  if (!sent_ || !showing_.day_night) {
    shown_.set_day(0.5f);
  }
}

float Skies::DarknessIn(int land) const {
  return sent_ && showing_.day_night && BiomeOf(land).has_night()
             ? Darkness(shown_.day())
             : 0.0f;
}

Atmosphere Skies::AirOver(int land, float wetness, float sight) const {
  const world::Biome& biome = BiomeOf(land);
  Atmosphere air = LookOf(land).atmosphere;
  if (sent_) {
    protocol::Sky coming;
    protocol::Sky going;
    if (const auto over = over_.find(land); over != over_.end()) {
      const float out = WeatherShare(shares_.Of(land));
      coming = over->second.coming();
      coming.set_strength(coming.strength() * out);
      going = over->second.going();
      going.set_strength(going.strength() * out);
    }
    coming.set_day(blend_.coming().day());
    air = AtmosphereUnder(land, coming, showing_, going);
  }
  air = Nearer(air, sight);
  // Rain doesn't reach past the land that it falls in.
  const bool dries =
      shares_.all().size() > 1 && biome.climate() != world::CLIMATE_TEMPERATE;
  air.wetness = dries ? 0.0f : wetness;
  // Wall clock, as for the server's days.
  air.moon_phase =
      MoonPhase(std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::system_clock::now().time_since_epoch())
                    .count());
  if (adjust_) {
    adjust_(air);
  }
  Paint(air, biome, DarknessIn(land));
  return air;
}

Atmosphere Skies::Air(float wetness, float sight) const {
  Atmosphere mixed;
  float share = 0.0f;
  for (const LandShare& one : shares_.all()) {
    const Atmosphere air = AirOver(one.land, wetness, sight);
    mixed =
        share > 0.0f ? Blend(mixed, air, one.share / (share + one.share)) : air;
    share += one.share;
  }
  const world::Biome& biome = BiomeOf(shares_.Most());
  const bool rainy = showing_.weather && !biome.has_winter() &&
                     (shown_.weather() == protocol::WEATHER_RAIN ||
                      shown_.weather() == protocol::WEATHER_STORM);
  mixed.raining = rainy ? shown_.strength() : 0.0f;
  if (sent_ && showing_.day_night && biome.has_night() && mixed.moon <= 0.0f) {
    mixed.rainbow = Rainbow(mixed.wetness, mixed.raining, mixed.sun[1]);
  }
  return mixed;
}

}  // namespace nanommo
