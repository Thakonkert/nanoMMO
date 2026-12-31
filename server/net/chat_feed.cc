#include "server/net/chat_feed.h"

#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "absl/log/log.h"
#include "absl/status/status.h"
#include "absl/status/statusor.h"
#include "absl/time/clock.h"
#include "absl/time/time.h"
#include "asio/post.hpp"

#include "server/telemetry/threads.h"

namespace nanommo {

ChatFeed::ChatFeed(asio::io_context& io, Redis& redis, const std::string& world,
                   std::string instance, Metrics& metrics, Hear hear)
    : io_(io),
      metrics_(metrics),
      reader_(redis, world, std::move(instance)),
      hear_(std::move(hear)) {
  // Before the thread, so that no line said from here on is missed.
  if (const absl::Status started = reader_.Start(); !started.ok()) {
    LOG(ERROR) << "couldn't read the chat of the other instances yet: "
               << started;
  }
  asio::post(thread_, [this] {
    NameThisThread("chat");
    Run();
  });
}

ChatFeed::~ChatFeed() {
  stopping_ = true;
  thread_.join();
}

void ChatFeed::Run() {
  bool lost = false;
  while (!stopping_) {
    absl::StatusOr<std::vector<ChatNewsReader::Entry>> entries =
        reader_.Next(kWait);
    // Log changes of state, not each try.
    if (const bool failed = !entries.ok(); failed != lost) {
      lost = failed;
      if (lost) {
        LOG(ERROR) << "lost the chat of the other instances: "
                   << entries.status();
      } else {
        LOG(INFO) << "reading the chat of the other instances again";
      }
    }
    if (!entries.ok()) {
      std::this_thread::sleep_for(kWait);
      continue;
    }
    if (entries->empty()) {
      continue;
    }
    asio::post(io_, [hear = hear_, &metrics = metrics_,
                     entries = *std::move(entries)] {
      for (const ChatNewsReader::Entry& entry : entries) {
        metrics.ObserveChatRelay(
            absl::ToChronoNanoseconds(absl::Now() - entry.told));
        hear(entry.news);
      }
    });
  }
}

}  // namespace nanommo
