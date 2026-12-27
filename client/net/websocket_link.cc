#include "client/net/websocket_link.h"

#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

#include <emscripten.h>
#include <emscripten/websocket.h>
#include "absl/memory/memory.h"
#include "absl/strings/str_cat.h"

namespace nanommo {
namespace {

// Milliseconds.
constexpr double kOpenWait = 10000.0;
constexpr double kAnswerWait = 10000.0;

}  // namespace

absl::StatusOr<std::unique_ptr<WebSocket>> WebSocket::Open(
    const std::string& url) {
  EmscriptenWebSocketCreateAttributes attributes;
  emscripten_websocket_init_create_attributes(&attributes);
  attributes.url = url.c_str();
  attributes.createOnMainThread = true;
  const EMSCRIPTEN_WEBSOCKET_T handle = emscripten_websocket_new(&attributes);
  if (handle <= 0) {
    return absl::UnavailableError(absl::StrCat("couldn't open ", url));
  }
  std::unique_ptr<WebSocket> socket = absl::WrapUnique(new WebSocket(handle));
  emscripten_websocket_set_onopen_callback(handle, socket.get(), OnOpen);
  emscripten_websocket_set_onmessage_callback(handle, socket.get(), OnMessage);
  emscripten_websocket_set_onerror_callback(handle, socket.get(), OnError);
  emscripten_websocket_set_onclose_callback(handle, socket.get(), OnClose);
  return socket;
}

WebSocket::WebSocket(EMSCRIPTEN_WEBSOCKET_T socket)
    : socket_(socket), created_at_(emscripten_get_now()) {}

WebSocket::~WebSocket() {
  emscripten_websocket_close(socket_, 1000, "");
  emscripten_websocket_delete(socket_);
}

absl::Status WebSocket::Send(std::string_view bytes) {
  if (state() != State::kOpen) {
    return absl::UnavailableError("the gateway closed the connection");
  }
  std::string owned(bytes);
  if (emscripten_websocket_send_binary(socket_, owned.data(),
                                       static_cast<uint32_t>(owned.size())) !=
      EMSCRIPTEN_RESULT_SUCCESS) {
    return absl::UnavailableError("couldn't send to the gateway");
  }
  return absl::OkStatus();
}

std::string WebSocket::Take() { return std::exchange(received_, {}); }

WebSocket::State WebSocket::state() const {
  if (closed_) {
    return State::kClosed;
  }
  if (opened_) {
    return State::kOpen;
  }
  return emscripten_get_now() - created_at_ < kOpenWait ? State::kConnecting
                                                        : State::kClosed;
}

bool WebSocket::OnOpen(int, const EmscriptenWebSocketOpenEvent*, void* self) {
  static_cast<WebSocket*>(self)->opened_ = true;
  return true;
}

bool WebSocket::OnMessage(int, const EmscriptenWebSocketMessageEvent* event,
                          void* self) {
  static_cast<WebSocket*>(self)->received_.append(
      reinterpret_cast<const char*>(event->data), event->numBytes);
  return true;
}

bool WebSocket::OnError(int, const EmscriptenWebSocketErrorEvent*, void* self) {
  static_cast<WebSocket*>(self)->closed_ = true;
  return true;
}

bool WebSocket::OnClose(int, const EmscriptenWebSocketCloseEvent*, void* self) {
  static_cast<WebSocket*>(self)->closed_ = true;
  return true;
}

LoginOverWebSocket::LoginOverWebSocket(std::string url,
                                       const protocol::LoginRequest& request)
    : url_(std::move(url)),
      socket_(WebSocket::Open(url_)),
      request_(Frame(request)) {}

std::optional<absl::StatusOr<protocol::LoginReply>> LoginOverWebSocket::Poll() {
  if (!socket_.ok()) {
    return socket_.status();
  }
  WebSocket& socket = **socket_;
  const WebSocket::State state = socket.state();
  if (state == WebSocket::State::kConnecting) {
    return std::nullopt;
  }
  if (!request_.empty()) {
    if (state == WebSocket::State::kClosed) {
      return absl::UnavailableError(
          absl::StrCat("couldn't reach the gateway at ", url_));
    }
    if (const absl::Status sent = socket.Send(std::exchange(request_, {}));
        !sent.ok()) {
      return sent;
    }
    sent_at_ = emscripten_get_now();
  }
  reader_.Append(socket.Take());
  if (const std::optional<std::string> message = reader_.Next()) {
    protocol::LoginReply reply;
    if (!reply.ParseFromString(*message)) {
      return absl::DataLossError("couldn't read the login server's reply");
    }
    return reply;
  }
  if (!reader_.status().ok()) {
    return reader_.status();
  }
  if (state == WebSocket::State::kClosed) {
    return absl::UnavailableError("the gateway closed before the answer");
  }
  if (emscripten_get_now() - sent_at_ > kAnswerWait) {
    return absl::DeadlineExceededError("the login server didn't answer");
  }
  return std::nullopt;
}

absl::StatusOr<std::unique_ptr<WebSocketLink>> WebSocketLink::Open(
    const std::string& url, const std::string& token) {
  absl::StatusOr<std::unique_ptr<WebSocket>> socket = WebSocket::Open(url);
  if (!socket.ok()) {
    return socket.status();
  }
  protocol::Hello hello;
  hello.set_token(token);
  hello.set_changes(true);
  hello.set_drops(true);
  hello.set_harvests(true);
  return absl::WrapUnique(new WebSocketLink(*std::move(socket), Frame(hello)));
}

void WebSocketLink::Poll() {
  const WebSocket::State state = socket_->state();
  if (state == WebSocket::State::kConnecting) {
    return;
  }
  if (state == WebSocket::State::kOpen && !hello_.empty() &&
      !socket_->Send(std::exchange(hello_, {})).ok()) {
    connected_ = false;
    return;
  }
  reader_.Append(socket_->Take());
  while (const std::optional<std::string> message = reader_.Next()) {
    if (!inbox_.Take(*message).ok()) {
      connected_ = false;
      return;
    }
  }
  if (!reader_.status().ok() || state == WebSocket::State::kClosed) {
    connected_ = false;
  }
}

void WebSocketLink::Send(const protocol::Input& input) {
  // Until the hello, there is no player to move.
  if (connected_ && hello_.empty() && !socket_->Send(Frame(input)).ok()) {
    connected_ = false;
  }
}

}  // namespace nanommo
