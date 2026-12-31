#include "client/ui/narrator.h"

#include <algorithm>
#include <cstdint>
#include <memory>
#include <string>
#include <utility>

namespace nanommo {

namespace {

bool CutsIn(Narrator::About about) {
  return about == Narrator::About::kWindow || about == Narrator::About::kFocus;
}

}  // namespace

Narrator::Narrator(std::unique_ptr<Voice> voice) : voice_(std::move(voice)) {}

void Narrator::Set(bool on, const Voice::Manner& manner) {
  if (on_ && !on) {
    Hush();
  }
  on_ = on;
  manner_ = manner;
}

void Narrator::Follow(About about, const std::string& text, uint32_t of) {
  State& last = last_[about];
  if (last.text == text && last.of == of) {
    return;
  }
  last = {.text = text, .of = of};
  if (text.empty()) {
    Drop(about);
  } else {
    Say(about, text);
  }
}

void Narrator::Say(About about, std::string text) {
  if (!on_ || text.empty()) {
    return;
  }
  if (CutsIn(about)) {
    voice_->Hush();
    Drop(about);
    const bool after = about == About::kFocus && !waiting_.empty() &&
                       waiting_.front().about == About::kWindow;
    waiting_.insert(waiting_.begin() + (after ? 1 : 0),
                    {.about = about, .text = std::move(text)});
    return;
  }
  if (about != About::kNews && about != About::kChat) {
    Drop(about);
  } else if (std::cmp_greater_equal(
                 std::ranges::count(waiting_, about, &Line::about),
                 kMostWaiting)) {
    waiting_.erase(std::ranges::find(waiting_, about, &Line::about));
  }
  waiting_.push_back({.about = about, .text = std::move(text)});
}

void Narrator::Update() {
  while (!waiting_.empty() && !voice_->Speaking()) {
    const Line line = std::move(waiting_.front());
    waiting_.pop_front();
    manner_.urgent = CutsIn(line.about);
    voice_->Speak(line.text, manner_);
    // A voice may take a moment to start, which would let the next line in.
    if (manner_.aloud) {
      break;
    }
  }
}

void Narrator::Hush() {
  waiting_.clear();
  voice_->Hush();
}

void Narrator::Drop(About about) {
  std::erase_if(waiting_,
                [about](const Line& line) { return line.about == about; });
}

}  // namespace nanommo
