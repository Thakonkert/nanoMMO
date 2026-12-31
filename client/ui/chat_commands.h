#ifndef NANOMMO_CLIENT_UI_CHAT_COMMANDS_H_
#define NANOMMO_CLIENT_UI_CHAT_COMMANDS_H_

#include <cstdint>
#include <map>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "common/content/skills.pb.h"
#include "common/protocol/nanommo.pb.h"

namespace nanommo {

/// The commands of the chat, such as "/w" and "/roll", for the completion of a
/// line.
std::vector<std::string> ChatCommands(bool game_master);

/// The lines of /help, untranslated.
std::span<const char* const> ChatHelp();
std::span<const char* const> GameMasterHelp();

/// Text of a /g command. All the parsers below return nullopt for other input.
std::optional<std::string> GuildLine(std::string_view typed);

std::optional<protocol::Whisper> WhisperLine(std::string_view typed);

std::optional<std::string> NearbyLine(std::string_view typed);

/// The upper limit, 100 for a plain /roll.
std::optional<uint32_t> RollLine(std::string_view typed);

std::optional<uint32_t> EmoteLine(
    std::string_view typed, const std::map<uint32_t, skills::Emote>& emotes);

std::optional<std::string> TradeName(std::string_view typed);

std::optional<std::string> WarName(std::string_view typed);

std::optional<protocol::PartyAction> PartyLine(std::string_view typed);

/// Parses /duel yes, no, yield or a player name.
std::optional<protocol::DuelAction> DuelLine(std::string_view typed);

std::optional<protocol::Report> ReportLine(std::string_view typed);

/// Meters. x points east and z south.
std::optional<protocol::Position> TeleportPlace(std::string_view typed);

std::optional<protocol::Summon> SummonLine(std::string_view typed);

std::optional<protocol::Side> SideLine(std::string_view typed);

bool VanishLine(std::string_view typed);

bool ShieldLine(std::string_view typed);

/// Match length, the last number of /battle [LOBBY] [MINUTES]. 0 if omitted.
std::optional<uint32_t> BattleMinutes(std::string_view typed);

/// Lobby length, the first of two numbers. nullopt for the campus default.
std::optional<uint32_t> LobbyMinutes(std::string_view typed);

/// Empty clears the override, for /time auto and /weather auto.
std::optional<protocol::SetTime> TimeLine(std::string_view typed);

std::optional<protocol::SetWeather> WeatherLine(std::string_view typed);

/// Up to 30 m/s, with the direction as a compass point or degrees from north.
std::optional<protocol::SetWeather> WindLine(std::string_view typed);

std::optional<protocol::Give> GiveLine(std::string_view typed);

std::optional<uint32_t> GoldAmount(std::string_view typed);

std::optional<std::string> SkillName(std::string_view typed);

/// 1 to 1440 minutes.
std::optional<protocol::Mute> MuteLine(std::string_view typed);

bool GameMasterLine(std::string_view typed, protocol::Input& input);

/// Returns false for an unknown command.
bool ChatLine(std::string_view typed, bool game_master, protocol::Input& input);

}  // namespace nanommo

#endif  // NANOMMO_CLIENT_UI_CHAT_COMMANDS_H_
