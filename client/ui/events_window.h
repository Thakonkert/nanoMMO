#ifndef NANOMMO_CLIENT_UI_EVENTS_WINDOW_H_
#define NANOMMO_CLIENT_UI_EVENTS_WINDOW_H_

#include <cstdint>
#include <deque>

#include "client/platform/touch.h"
#include "common/content/content.h"
#include "common/protocol/nanommo.pb.h"

namespace nanommo {

/// System messages such as loot. Emotes nearby are chat.
bool IsEvent(const protocol::Chat& line);

/// A refusal, which leaves the windows ten seconds after it. now is in Unix
/// seconds.
bool Lapsed(const protocol::Chat& line, int64_t now);

/// The newest refusal that hasn't lapsed, or null. now is in Unix seconds.
const protocol::Chat* LastRefusal(const std::deque<protocol::Chat>& lines,
                                  int64_t now);

void DrawEvent(const protocol::Chat& line, const Content& content);

/// Draws LastRefusal() at the cursor, for the menu, which covers the chat and
/// the events window.
void DrawLastRefusal(const std::deque<protocol::Chat>& lines,
                     const Content& content);

/// refusals shows what the server refused, for a chat that's closed.
void BuildEvents(const std::deque<protocol::Chat>& lines,
                 const Content& content, const Box& place, bool refusals,
                 bool* open);

}  // namespace nanommo

#endif  // NANOMMO_CLIENT_UI_EVENTS_WINDOW_H_
