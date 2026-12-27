#ifndef NANOMMO_SERVER_STORAGE_CHAT_LOG_H_
#define NANOMMO_SERVER_STORAGE_CHAT_LOG_H_

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include "absl/status/status.h"
#include "absl/status/statusor.h"
#include "absl/time/time.h"

#include "common/protocol/nanommo.pb.h"
#include "server/storage/redis.h"

namespace nanommo {

/// guild 0 is the world chat.
struct SaidLine {
  protocol::Chat line;
  uint32_t guild = 0;
};

/// A whisper went into the list of this character.
struct WhisperWaits {
  std::string name;
};

struct MutedPlayer {
  uint32_t id = 0;
  absl::Time until;
};

/// What the instances of a world tell each other.
using ChatNews = std::variant<SaidLine, WhisperWaits, MutedPlayer>;

/// Recent chat in Redis lists, newest first, shared by a world's instances, and
/// the stream that tells the other instances of it.
///
/// ```
///  chat:<world>              list, the last lines of the world
///  chat:<world>:guild:<id>   list, the last lines of a guild
///  whispers:<world>:<name>   list, until the character's instance takes it
///  chat:<world>:live         stream of ChatNews, read by each instance
/// ```
class ChatLog {
 public:
  /// Lines per world and per guild.
  static constexpr std::size_t kKept = 50;
  /// Seconds.
  static constexpr int64_t kWhispersWait = 24 * 60 * 60;
  /// Approximate length of the stream.
  static constexpr int kLive = 1000;

  /// `instance` signs the entries of the stream.
  ChatLog(Redis& redis, std::string instance)
      : redis_(redis), instance_(std::move(instance)) {}

  /// Lists the line and tells the other instances. guild 0 is the world chat.
  absl::Status Keep(const std::string& world, const protocol::Chat& line,
                    uint32_t guild = 0);

  /// Oldest first.
  absl::StatusOr<std::vector<protocol::Chat>> Earlier(const std::string& world,
                                                      uint32_t guild = 0);

  /// Queues a whisper for a player who isn't on this instance, and tells the
  /// others. Each one renews the TTL.
  absl::Status Wait(const std::string& world, const std::string& name,
                    const protocol::Chat& line);

  /// Oldest first. Removes them from the list.
  absl::StatusOr<std::vector<protocol::Chat>> TakeWaiting(
      const std::string& world, const std::string& name);

  absl::Status TellMute(const std::string& world, const MutedPlayer& mute);

 private:
  /// XADD with these fields.
  std::vector<std::string> Tell(const std::string& world,
                                std::vector<std::string> fields) const;

  Redis& redis_;
  std::string instance_;
};

/// Reads the news of a world's other instances, in order. Blocks, so it needs a
/// connection that nothing else uses.
class ChatNewsReader {
 public:
  struct Entry {
    ChatNews news;
    /// By the clock of Redis.
    absl::Time told;
  };

  ChatNewsReader(Redis& redis, const std::string& world, std::string instance);

  /// Starts after the newest entry. Next() does it if this failed.
  absl::Status Start();

  /// Waits up to `most`. Empty without news. Leaves out what `instance` told.
  absl::StatusOr<std::vector<Entry>> Next(std::chrono::milliseconds most);

 private:
  Redis& redis_;
  std::string key_;
  std::string instance_;
  /// Id of the last entry read, empty before Start().
  std::string last_;
};

}  // namespace nanommo

#endif  // NANOMMO_SERVER_STORAGE_CHAT_LOG_H_
