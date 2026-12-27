#include "server/storage/chat_log.h"

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <map>
#include <optional>
#include <ranges>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "absl/status/status.h"
#include "absl/strings/ascii.h"
#include "absl/strings/numbers.h"
#include "absl/strings/str_cat.h"
#include "absl/time/time.h"

namespace nanommo {

namespace {

std::string ChatKey(const std::string& world, uint32_t guild) {
  return guild == 0 ? absl::StrCat("chat:", world)
                    : absl::StrCat("chat:", world, ":guild:", guild);
}

std::string LiveKey(const std::string& world) {
  return absl::StrCat("chat:", world, ":live");
}

// Character names are unique regardless of case.
std::string WaitingKey(const std::string& world, const std::string& name) {
  return absl::StrCat("whispers:", world, ":", absl::AsciiStrToLower(name));
}

// Reverses to oldest first and skips entries that don't parse.
std::vector<protocol::Chat> Lines(const std::vector<std::string>& kept) {
  std::vector<protocol::Chat> lines;
  for (const std::string& bytes : std::views::reverse(kept)) {
    protocol::Chat line;
    if (line.ParseFromString(bytes)) {
      lines.push_back(std::move(line));
    }
  }
  return lines;
}

// Fields of an entry in the stream, beside "from".
constexpr char kFrom[] = "from";
constexpr char kLine[] = "line";
constexpr char kGuild[] = "guild";
constexpr char kWhisper[] = "whisper";
constexpr char kMute[] = "mute";
constexpr char kUntil[] = "until";

// nullopt for a kind that a newer instance added.
std::optional<ChatNews> NewsOf(const std::map<std::string, std::string>& read) {
  const auto number = [&read](const char* name) {
    const auto field = read.find(name);
    int64_t value = 0;
    return field != read.end() && absl::SimpleAtoi(field->second, &value)
               ? value
               : 0;
  };
  if (const auto line = read.find(kLine); line != read.end()) {
    SaidLine said{.guild = static_cast<uint32_t>(number(kGuild))};
    if (!said.line.ParseFromString(line->second)) {
      return std::nullopt;
    }
    return said;
  }
  if (const auto name = read.find(kWhisper); name != read.end()) {
    return WhisperWaits{.name = name->second};
  }
  if (read.contains(kMute)) {
    return MutedPlayer{.id = static_cast<uint32_t>(number(kMute)),
                       .until = absl::FromUnixSeconds(number(kUntil))};
  }
  return std::nullopt;
}

// An entry's id is "<Unix ms>-<sequence>".
absl::Time TimeOf(std::string_view id) {
  int64_t ms = 0;
  return absl::SimpleAtoi(id.substr(0, id.find('-')), &ms)
             ? absl::FromUnixMillis(ms)
             : absl::InfinitePast();
}

}  // namespace

std::vector<std::string> ChatLog::Tell(const std::string& world,
                                       std::vector<std::string> fields) const {
  std::vector<std::string> add = {
      "XADD", LiveKey(world), "MAXLEN", "~", absl::StrCat(kLive),
      "*",    kFrom,          instance_};
  add.insert(add.end(), std::make_move_iterator(fields.begin()),
             std::make_move_iterator(fields.end()));
  return add;
}

absl::Status ChatLog::Keep(const std::string& world, const protocol::Chat& line,
                           uint32_t guild) {
  const std::string key = ChatKey(world, guild);
  const std::string bytes = line.SerializeAsString();
  return redis_.Transaction(
      {{"LPUSH", key, bytes},
       {"LTRIM", key, "0", absl::StrCat(kKept - 1)},
       Tell(world, {kLine, bytes, kGuild, absl::StrCat(guild)})});
}

absl::StatusOr<std::vector<protocol::Chat>> ChatLog::Earlier(
    const std::string& world, uint32_t guild) {
  const absl::StatusOr<std::vector<std::vector<std::string>>> kept =
      redis_.Pipeline(
          {{"LRANGE", ChatKey(world, guild), "0", absl::StrCat(kKept - 1)}});
  if (!kept.ok()) {
    return kept.status();
  }
  return Lines(kept->front());
}

absl::Status ChatLog::Wait(const std::string& world, const std::string& name,
                           const protocol::Chat& line) {
  const std::string key = WaitingKey(world, name);
  return redis_.Transaction({{"LPUSH", key, line.SerializeAsString()},
                             {"LTRIM", key, "0", absl::StrCat(kKept - 1)},
                             {"EXPIRE", key, absl::StrCat(kWhispersWait)},
                             Tell(world, {kWhisper, name})});
}

absl::StatusOr<std::vector<protocol::Chat>> ChatLog::TakeWaiting(
    const std::string& world, const std::string& name) {
  // One command, since another instance may add a whisper at the same time.
  const absl::StatusOr<std::vector<std::vector<std::string>>> taken =
      redis_.Pipeline({{"LPOP", WaitingKey(world, name), absl::StrCat(kKept)}});
  if (!taken.ok()) {
    return taken.status();
  }
  return Lines(taken->front());
}

absl::Status ChatLog::TellMute(const std::string& world,
                               const MutedPlayer& mute) {
  return redis_
      .Command(Tell(world, {kMute, absl::StrCat(mute.id), kUntil,
                            absl::StrCat(absl::ToUnixSeconds(mute.until))}))
      .status();
}

ChatNewsReader::ChatNewsReader(Redis& redis, const std::string& world,
                               std::string instance)
    : redis_(redis), key_(LiveKey(world)), instance_(std::move(instance)) {}

absl::Status ChatNewsReader::Start() {
  // "+" reads the last entry.
  const absl::StatusOr<std::vector<Redis::Entry>> newest =
      redis_.Read({"XREAD", "STREAMS", key_, "+"});
  if (!newest.ok()) {
    return newest.status();
  }
  last_ = newest->empty() ? "0-0" : newest->back().id;
  return absl::OkStatus();
}

absl::StatusOr<std::vector<ChatNewsReader::Entry>> ChatNewsReader::Next(
    std::chrono::milliseconds most) {
  if (last_.empty()) {
    if (absl::Status started = Start(); !started.ok()) {
      return started;
    }
  }
  const absl::StatusOr<std::vector<Redis::Entry>> read =
      redis_.Read({"XREAD", "COUNT", "100", "BLOCK", absl::StrCat(most.count()),
                   "STREAMS", key_, last_});
  if (!read.ok()) {
    return read.status();
  }
  std::vector<Entry> entries;
  for (const Redis::Entry& entry : *read) {
    last_ = entry.id;
    std::map<std::string, std::string> fields;
    for (std::size_t i = 0; i + 1 < entry.fields.size(); i += 2) {
      fields[entry.fields[i]] = entry.fields[i + 1];
    }
    if (fields[kFrom] == instance_) {
      continue;
    }
    if (std::optional<ChatNews> news = NewsOf(fields)) {
      entries.push_back({.news = *std::move(news), .told = TimeOf(entry.id)});
    }
  }
  return entries;
}

}  // namespace nanommo
