#ifndef NANOMMO_SERVER_NET_FRIEND_SERVICE_H_
#define NANOMMO_SERVER_NET_FRIEND_SERVICE_H_

#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include "absl/status/statusor.h"

#include "common/protocol/nanommo.pb.h"
#include "server/net/clients.h"
#include "server/net/guild_service.h"
#include "server/storage/storage_thread.h"
#include "server/world/copies.h"

namespace nanommo {

/// The friends lists of the players here, and the news of who comes and goes.
///
/// ```
///  Act(add, remove, look) --> storage thread: Friends::Add(), Remove()
///                                             Read()
///                                               |
///  Add(), at login --------------------------> lists_
///  Announce(), a friend came or went --------> lists_, a line in the chat
///                                               |
///  SendNews(), after the tick <-- news_ --------+--> World{friends}
/// ```
class FriendService {
 public:
  using List = std::vector<protocol::Friend>;

  FriendService(std::string world, StorageThread& storage, Copies& copies,
                Clients& clients, const GuildService& guilds);

  /// The list from MySQL, and who on it is playing by the leases in Redis. On
  /// the storage thread.
  static absl::StatusOr<List> Read(Stores& stores, const std::string& world,
                                   uint32_t id);

  /// At login.
  void Add(uint32_t id, absl::StatusOr<List> list);

  void Leave(uint32_t id);

  /// Tells those who have the player on their list, except for guild mates, who
  /// read it in the channel of the guild, and for a hidden game master.
  void Announce(uint32_t id, bool online);

  void Act(uint32_t id, const protocol::FriendAction& action);

  /// Sends the lists that changed.
  void SendNews();

 private:
  void Befriend(uint32_t id, const std::string& name);
  void Unfriend(uint32_t id, std::string_view name);

  /// Runs change(Stores&) on the storage thread, which returns the name of who
  /// was added or removed, and reads the list again. Calls done(name) if both
  /// succeeded.
  template <typename Change, typename Done>
  void Run(uint32_t id, Change change, Done done);

  void Show(uint32_t id);

  std::string world_;
  StorageThread& storage_;
  Copies& copies_;
  Clients& clients_;
  const GuildService& guilds_;
  std::map<uint32_t, List> lists_;
  std::set<uint32_t> news_;
};

}  // namespace nanommo

#endif  // NANOMMO_SERVER_NET_FRIEND_SERVICE_H_
