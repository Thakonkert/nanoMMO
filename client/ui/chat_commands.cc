#include "client/ui/chat_commands.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <map>
#include <numbers>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "absl/strings/ascii.h"
#include "absl/strings/numbers.h"
#include "absl/strings/str_join.h"
#include "absl/strings/str_split.h"

#include "client/i18n/translations.h"
#include "common/protocol/positions.h"

namespace nanommo {

namespace {

constexpr std::array<const char*, 15> kHelp = {
    N_("/s and a line says it to the players nearby."),
    N_("/wave and the other emotes in the skills window show the players "
       "nearby what you do."),
    N_("/roll, or /roll and a number, rolls dice for the players nearby to "
       "see."),
    N_("/g and a line says it to your guild."),
    N_("/w, a name and a line whispers it to that player alone."),
    N_("/r and a line answers whoever whispered to you last."),
    N_("/trade and a name asks that player to trade."),
    N_("/duel and a name asks that player to duel."),
    N_("/invite and a name asks that player to join your party."),
    N_("/leave takes you out of your party."),
    N_("/war and a guild's name asks that guild to war."),
    N_("/report, a name and what they did tells the game masters."),
    N_("Shift and a click on an item in your bag puts it in the line."),
    N_("/loc puts your place in the line, and a click on a place in the chat "
       "pins it on the map."),
    N_("/help shows these again."),
};
constexpr std::array<const char*, 17> kGameMasterHelp = {
    N_("/tp and two numbers takes you there."),
    N_("/summon and a name brings that player to you, or after to and another "
       "name, to that player."),
    N_("/side, a name, with and another name puts the first player in the "
       "faction of the second."),
    N_("/restart and a name starts that player's quests over."),
    N_("/invisible hides you from monsters and players."),
    N_("/invincible keeps you from harm, or lets you be hurt again."),
    N_("/battle and minutes for the lobbies and the fight opens Campus "
       "Martius."),
    N_("/time and noon, an hour or auto sets the time of day."),
    N_("/weather and rain, storm or auto sets the weather."),
    N_("/wind and a speed and north or degrees turns the wind."),
    N_("/give and an item's name, with how many, puts it in your bag."),
    N_("/aurei and a number gives you that many aurei."),
    N_("/learn and a skill's name teaches it to you at once."),
    N_("/kick and a name sends that player out of the world."),
    N_("/mute, a name and minutes from 1 to 1440 keeps that player from "
       "talking."),
    N_("/ban and a name keeps that player's account from logging in."),
    N_("/unban and a name lets that player's account in again."),
};

constexpr std::array<std::string_view, 13> kCommands = {
    "/s",      "/roll",  "/g",   "/w",      "/r",    "/trade", "/duel",
    "/invite", "/leave", "/war", "/report", "/help", "/loc"};
constexpr std::array<std::string_view, 17> kGameMasterCommands = {
    "/tp",     "/summon", "/side",    "/restart", "/invisible", "/invincible",
    "/battle", "/time",   "/weather", "/wind",    "/give",      "/aurei",
    "/learn",  "/kick",   "/mute",    "/ban",     "/unban"};

std::optional<std::string> NameAfter(std::string_view typed,
                                     std::string_view command) {
  const std::vector<std::string_view> parts =
      absl::StrSplit(typed, ' ', absl::SkipWhitespace());
  if (parts.size() != 2 || parts[0] != command) {
    return std::nullopt;
  }
  return std::string(parts[1]);
}

}  // namespace

std::vector<std::string> ChatCommands(bool game_master) {
  std::vector<std::string> commands(kCommands.begin(), kCommands.end());
  if (game_master) {
    commands.insert(commands.end(), kGameMasterCommands.begin(),
                    kGameMasterCommands.end());
  }
  return commands;
}

std::span<const char* const> ChatHelp() { return kHelp; }

std::span<const char* const> GameMasterHelp() { return kGameMasterHelp; }

std::optional<std::string> GuildLine(std::string_view typed) {
  constexpr std::string_view kCommand = "/g ";
  if (!typed.starts_with(kCommand)) {
    return std::nullopt;
  }
  return std::string(typed.substr(kCommand.size()));
}

std::optional<protocol::Whisper> WhisperLine(std::string_view typed) {
  constexpr std::string_view kCommand = "/w ";
  if (!typed.starts_with(kCommand)) {
    return std::nullopt;
  }
  const std::pair<std::string_view, std::string_view> parts =
      absl::StrSplit(typed.substr(kCommand.size()), absl::MaxSplits(' ', 1));
  protocol::Whisper whisper;
  whisper.set_name(parts.first);
  whisper.set_text(parts.second);
  return whisper;
}

std::optional<std::string> NearbyLine(std::string_view typed) {
  constexpr std::string_view kCommand = "/s ";
  if (!typed.starts_with(kCommand)) {
    return std::nullopt;
  }
  return std::string(typed.substr(kCommand.size()));
}

std::optional<uint32_t> RollLine(std::string_view typed) {
  if (typed == "/roll") {
    return 100;
  }
  uint32_t most = 0;
  constexpr std::string_view kCommand = "/roll ";
  if (!typed.starts_with(kCommand) ||
      !absl::SimpleAtoi(
          absl::StripAsciiWhitespace(typed.substr(kCommand.size())), &most)) {
    return std::nullopt;
  }
  // /roll 0 becomes 1, which the server rejects with an error.
  return std::max(most, 1u);
}

std::optional<uint32_t> EmoteLine(
    std::string_view typed, const std::map<uint32_t, skills::Emote>& emotes) {
  if (!typed.starts_with('/')) {
    return std::nullopt;
  }
  const std::string_view name = absl::StripAsciiWhitespace(typed.substr(1));
  for (const auto& [id, emote] : emotes) {
    if (emote.name() == name) {
      return id;
    }
  }
  return std::nullopt;
}

std::optional<std::string> TradeName(std::string_view typed) {
  constexpr std::string_view kCommand = "/trade ";
  if (!typed.starts_with(kCommand)) {
    return std::nullopt;
  }
  return std::string(typed.substr(kCommand.size()));
}

std::optional<std::string> WarName(std::string_view typed) {
  constexpr std::string_view kCommand = "/war ";
  if (!typed.starts_with(kCommand)) {
    return std::nullopt;
  }
  return std::string(typed.substr(kCommand.size()));
}

std::optional<protocol::DuelAction> DuelLine(std::string_view typed) {
  constexpr std::string_view kCommand = "/duel ";
  if (!typed.starts_with(kCommand)) {
    return std::nullopt;
  }
  const std::string_view what = typed.substr(kCommand.size());
  protocol::DuelAction action;
  if (what == "yes") {
    action.set_accept(true);
  } else if (what == "no") {
    action.set_decline(true);
  } else if (what == "yield") {
    action.set_yield(true);
  } else {
    action.set_ask(std::string(what));
  }
  return action;
}

std::optional<protocol::PartyAction> PartyLine(std::string_view typed) {
  protocol::PartyAction action;
  if (typed == "/leave") {
    action.set_leave(true);
  } else if (std::optional<std::string> name = NameAfter(typed, "/invite")) {
    action.set_invite(*std::move(name));
  } else {
    return std::nullopt;
  }
  return action;
}

std::optional<protocol::Report> ReportLine(std::string_view typed) {
  constexpr std::string_view kCommand = "/report ";
  if (!typed.starts_with(kCommand)) {
    return std::nullopt;
  }
  const std::pair<std::string_view, std::string_view> parts =
      absl::StrSplit(typed.substr(kCommand.size()), absl::MaxSplits(' ', 1));
  protocol::Report report;
  report.set_name(parts.first);
  report.set_reason(parts.second);
  return report;
}

std::optional<protocol::Position> TeleportPlace(std::string_view typed) {
  constexpr std::string_view kCommand = "/tp ";
  if (!typed.starts_with(kCommand)) {
    return std::nullopt;
  }
  const std::vector<std::string_view> parts = absl::StrSplit(
      typed.substr(kCommand.size()), ' ', absl::SkipWhitespace());
  float x = 0.0f;
  float z = 0.0f;
  if (parts.size() != 2 || !absl::SimpleAtof(parts[0], &x) ||
      !absl::SimpleAtof(parts[1], &z) || !std::isfinite(x) ||
      !std::isfinite(z)) {
    return std::nullopt;
  }
  return ToProtocol({.x = x, .z = z});
}

std::optional<protocol::Summon> SummonLine(std::string_view typed) {
  constexpr std::string_view kCommand = "/summon ";
  if (!typed.starts_with(kCommand)) {
    return std::nullopt;
  }
  const std::vector<std::string_view> parts = absl::StrSplit(
      typed.substr(kCommand.size()), ' ', absl::SkipWhitespace());
  if (parts.size() != 1 && (parts.size() != 3 || parts[1] != "to")) {
    return std::nullopt;
  }
  protocol::Summon summon;
  summon.set_name(parts[0]);
  if (parts.size() == 3) {
    summon.set_to(parts[2]);
  }
  return summon;
}

std::optional<protocol::Side> SideLine(std::string_view typed) {
  constexpr std::string_view kCommand = "/side ";
  if (!typed.starts_with(kCommand)) {
    return std::nullopt;
  }
  const std::vector<std::string_view> parts = absl::StrSplit(
      typed.substr(kCommand.size()), ' ', absl::SkipWhitespace());
  if (parts.size() != 3 || parts[1] != "with") {
    return std::nullopt;
  }
  protocol::Side side;
  side.set_name(parts[0]);
  side.set_with(parts[2]);
  return side;
}

bool VanishLine(std::string_view typed) { return typed == "/invisible"; }

bool ShieldLine(std::string_view typed) { return typed == "/invincible"; }

std::optional<uint32_t> BattleMinutes(std::string_view typed) {
  if (typed == "/battle") {
    return 0;
  }
  constexpr std::string_view kCommand = "/battle ";
  if (!typed.starts_with(kCommand)) {
    return std::nullopt;
  }
  const std::vector<std::string_view> parts = absl::StrSplit(
      typed.substr(kCommand.size()), ' ', absl::SkipWhitespace());
  uint32_t lobby = 0;
  uint32_t minutes = 0;
  if (parts.empty() || parts.size() > 2 ||
      !absl::SimpleAtoi(parts.back(), &minutes) ||
      (parts.size() == 2 && !absl::SimpleAtoi(parts.front(), &lobby))) {
    return std::nullopt;
  }
  return minutes;
}

std::optional<uint32_t> LobbyMinutes(std::string_view typed) {
  constexpr std::string_view kCommand = "/battle ";
  if (!BattleMinutes(typed) || !typed.starts_with(kCommand)) {
    return std::nullopt;
  }
  const std::vector<std::string_view> parts = absl::StrSplit(
      typed.substr(kCommand.size()), ' ', absl::SkipWhitespace());
  uint32_t lobby = 0;
  if (parts.size() != 2 || !absl::SimpleAtoi(parts.front(), &lobby)) {
    return std::nullopt;
  }
  return lobby;
}

std::optional<protocol::SetTime> TimeLine(std::string_view typed) {
  constexpr std::string_view kCommand = "/time ";
  if (!typed.starts_with(kCommand)) {
    return std::nullopt;
  }
  const std::string_view what = typed.substr(kCommand.size());
  protocol::SetTime time;
  float hour = 0.0f;
  if (what == "midnight") {
    time.set_day(0.0f);
  } else if (what == "sunrise") {
    time.set_day(0.25f);
  } else if (what == "noon") {
    time.set_day(0.5f);
  } else if (what == "sunset") {
    time.set_day(0.75f);
  } else if (absl::SimpleAtof(what, &hour) && hour >= 0.0f && hour <= 24.0f) {
    time.set_day(std::fmod(hour, 24.0f) / 24.0f);
  } else if (what != "auto") {
    return std::nullopt;
  }
  return time;
}

std::optional<protocol::SetWeather> WeatherLine(std::string_view typed) {
  constexpr std::string_view kCommand = "/weather ";
  if (!typed.starts_with(kCommand)) {
    return std::nullopt;
  }
  const std::vector<std::string_view> parts = absl::StrSplit(
      typed.substr(kCommand.size()), ' ', absl::SkipWhitespace());
  protocol::SetWeather set;
  if (parts.size() == 1 && parts[0] == "auto") {
    return set;
  }
  protocol::Weather weather = protocol::WEATHER_CLEAR;
  float strength = 1.0f;
  if (parts.empty() || parts.size() > 2 ||
      !protocol::Weather_Parse(
          absl::StrCat("WEATHER_", absl::AsciiStrToUpper(parts[0])),
          &weather) ||
      (parts.size() == 2 && (!absl::SimpleAtof(parts[1], &strength) ||
                             strength < 0.0f || strength > 1.0f))) {
    return std::nullopt;
  }
  set.set_weather(weather);
  set.set_strength(strength);
  return set;
}

std::optional<protocol::SetWeather> WindLine(std::string_view typed) {
  constexpr std::string_view kCommand = "/wind ";
  if (!typed.starts_with(kCommand)) {
    return std::nullopt;
  }
  const std::vector<std::string_view> parts = absl::StrSplit(
      typed.substr(kCommand.size()), ' ', absl::SkipWhitespace());
  float speed = 0.0f;
  float degrees = 0.0f;
  if (parts.size() != 2 || !absl::SimpleAtof(parts[0], &speed) ||
      speed < 0.0f || speed > 30.0f) {
    return std::nullopt;
  }
  if (parts[1] == "east") {
    degrees = 90.0f;
  } else if (parts[1] == "south") {
    degrees = 180.0f;
  } else if (parts[1] == "west") {
    degrees = 270.0f;
  } else if (parts[1] != "north" && (!absl::SimpleAtof(parts[1], &degrees) ||
                                     degrees < 0.0f || degrees > 360.0f)) {
    return std::nullopt;
  }
  const float turn = degrees * std::numbers::pi_v<float> / 180.0f;
  protocol::SetWeather set;
  set.mutable_wind()->set_x(speed * std::sin(turn));
  set.mutable_wind()->set_z(-speed * std::cos(turn));
  return set;
}

std::optional<protocol::Give> GiveLine(std::string_view typed) {
  constexpr std::string_view kCommand = "/give ";
  if (!typed.starts_with(kCommand)) {
    return std::nullopt;
  }
  std::vector<std::string_view> parts = absl::StrSplit(
      typed.substr(kCommand.size()), ' ', absl::SkipWhitespace());
  if (parts.empty()) {
    return std::nullopt;
  }
  protocol::Give give;
  uint32_t count = 0;
  if (parts.size() > 1 && absl::SimpleAtoi(parts.back(), &count)) {
    give.set_count(count);
    parts.pop_back();
  }
  give.set_item(absl::StrJoin(parts, " "));
  return give;
}

std::optional<uint32_t> GoldAmount(std::string_view typed) {
  constexpr std::string_view kCommand = "/aurei ";
  uint32_t gold = 0;
  if (!typed.starts_with(kCommand) ||
      !absl::SimpleAtoi(typed.substr(kCommand.size()), &gold) || gold == 0) {
    return std::nullopt;
  }
  return gold;
}

std::optional<std::string> SkillName(std::string_view typed) {
  constexpr std::string_view kCommand = "/learn ";
  if (!typed.starts_with(kCommand)) {
    return std::nullopt;
  }
  const std::vector<std::string_view> parts = absl::StrSplit(
      typed.substr(kCommand.size()), ' ', absl::SkipWhitespace());
  if (parts.empty()) {
    return std::nullopt;
  }
  return absl::StrJoin(parts, " ");
}

std::optional<protocol::Mute> MuteLine(std::string_view typed) {
  constexpr std::string_view kCommand = "/mute ";
  if (!typed.starts_with(kCommand)) {
    return std::nullopt;
  }
  const std::vector<std::string_view> parts = absl::StrSplit(
      typed.substr(kCommand.size()), ' ', absl::SkipWhitespace());
  uint32_t minutes = 0;
  if (parts.size() != 2 || !absl::SimpleAtoi(parts[1], &minutes) ||
      minutes < 1 || minutes > 24 * 60) {
    return std::nullopt;
  }
  protocol::Mute mute;
  mute.set_name(parts[0]);
  mute.set_minutes(minutes);
  return mute;
}

bool GameMasterLine(std::string_view typed, protocol::Input& input) {
  if (std::optional<protocol::Position> place = TeleportPlace(typed)) {
    *input.mutable_teleport() = *std::move(place);
  } else if (std::optional<protocol::Summon> summon = SummonLine(typed)) {
    *input.mutable_summon() = *std::move(summon);
  } else if (std::optional<protocol::Side> side = SideLine(typed)) {
    *input.mutable_side() = *std::move(side);
  } else if (std::optional<std::string> whose = NameAfter(typed, "/restart")) {
    input.set_start_over(*std::move(whose));
  } else if (VanishLine(typed)) {
    input.set_vanish(true);
  } else if (ShieldLine(typed)) {
    input.set_invincible(true);
  } else if (const std::optional<uint32_t> minutes = BattleMinutes(typed)) {
    input.set_battle(*minutes);
    if (const std::optional<uint32_t> lobby = LobbyMinutes(typed)) {
      input.set_lobby(*lobby);
    }
  } else if (std::optional<protocol::SetTime> time = TimeLine(typed)) {
    *input.mutable_time() = *std::move(time);
  } else if (std::optional<protocol::SetWeather> weather = WeatherLine(typed)) {
    *input.mutable_weather() = *std::move(weather);
  } else if (std::optional<protocol::SetWeather> wind = WindLine(typed)) {
    *input.mutable_weather() = *std::move(wind);
  } else if (std::optional<protocol::Give> give = GiveLine(typed)) {
    *input.mutable_give() = *std::move(give);
  } else if (const std::optional<uint32_t> gold = GoldAmount(typed)) {
    input.set_gold(*gold);
  } else if (std::optional<std::string> skill = SkillName(typed)) {
    input.set_teach(*std::move(skill));
  } else if (std::optional<std::string> kicked = NameAfter(typed, "/kick")) {
    input.set_kick(*std::move(kicked));
  } else if (std::optional<protocol::Mute> mute = MuteLine(typed)) {
    *input.mutable_mute() = *std::move(mute);
  } else if (std::optional<std::string> banned = NameAfter(typed, "/ban")) {
    input.set_ban(*std::move(banned));
  } else if (std::optional<std::string> let_in = NameAfter(typed, "/unban")) {
    input.set_unban(*std::move(let_in));
  } else {
    return false;
  }
  return true;
}

bool ChatLine(std::string_view typed, bool game_master,
              protocol::Input& input) {
  if (const std::optional<std::string> to_guild = GuildLine(typed)) {
    input.mutable_guild()->set_say(*to_guild);
  } else if (std::optional<protocol::Whisper> whisper = WhisperLine(typed)) {
    *input.mutable_whisper() = *std::move(whisper);
  } else if (std::optional<std::string> nearby = NearbyLine(typed)) {
    input.set_nearby(*std::move(nearby));
  } else if (const std::optional<uint32_t> most = RollLine(typed)) {
    input.set_roll(*most);
  } else if (const std::optional<std::string> trader = TradeName(typed)) {
    input.mutable_trade()->set_ask(*trader);
  } else if (const std::optional<std::string> war = WarName(typed)) {
    input.mutable_guild()->set_war(*war);
  } else if (std::optional<protocol::DuelAction> duel = DuelLine(typed)) {
    *input.mutable_duel() = *std::move(duel);
  } else if (std::optional<protocol::PartyAction> party = PartyLine(typed)) {
    *input.mutable_party() = *std::move(party);
  } else if (std::optional<protocol::Report> report = ReportLine(typed)) {
    *input.mutable_report() = *std::move(report);
  } else if (!game_master || !GameMasterLine(typed, input)) {
    if (typed.starts_with('/')) {
      return false;
    }
    input.set_say(std::string(typed));
  }
  return true;
}

}  // namespace nanommo
