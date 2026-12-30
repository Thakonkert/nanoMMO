#include "client/cinematics/reel.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <string_view>
#include <utility>

namespace nanommo {

namespace {

// Of a line on the screen at this time, or -1.
int LineAt(const cinema::Shot& shot, float seconds) {
  for (int i = 0; i < shot.lines_size(); ++i) {
    const cinema::Line& line = shot.lines(i);
    if (seconds >= line.at() && seconds < line.at() + line.lasts()) {
      return i;
    }
  }
  return -1;
}

// UTF-8, without the bytes that go on with a letter.
int LettersOf(std::string_view text) {
  return static_cast<int>(std::ranges::count_if(
      text, [](char byte) { return (byte & 0xC0) != 0x80; }));
}

float Share(float passed, float lasts) {
  return lasts > 0.0f ? std::clamp(passed / lasts, 0.0f, 1.0f) : 1.0f;
}

}  // namespace

void Reel::Start(cinematics::Cinematic cinematic) {
  cinematic_ = std::move(cinematic);
  black_from_ = 0.0f;
  Open(0);
  Enter(Phase::kLeaving);
}

void Reel::Enter(Phase phase) {
  phase_ = phase;
  since_ = 0.0f;
}

void Reel::Open(int shot) {
  shot_ = shot;
  seconds_ = 0.0f;
  hurried_to_ = 0.0f;
  read_ = -1;
}

void Reel::JumpTo(int shot) {
  Open(std::clamp(shot, 0, cinematic_.shots_size() - 1));
  Enter(Phase::kShowing);
}

void Reel::Next() {
  if (phase_ != Phase::kShowing || hurries()) {
    return;
  }
  const cinema::Shot& shot = Current();
  const int now = LineAt(shot, seconds_);
  if (now >= 0 && now != read_ && typed() < LettersOf(shot.lines(now).text())) {
    read_ = now;
    return;
  }
  const auto next = std::ranges::find_if(
      shot.lines(),
      [this](const cinema::Line& line) { return line.at() > seconds_; });
  hurried_to_ = next != shot.lines().end() ? next->at() : shot.seconds();
}

void Reel::Skip() {
  if (phase_ == Phase::kIdle || phase_ == Phase::kReturning ||
      phase_ == Phase::kClosing) {
    return;
  }
  black_from_ = black();
  // The game is still on the screen, which goes back without a cut.
  Enter(phase_ == Phase::kLeaving ? Phase::kReturning : Phase::kClosing);
}

float Reel::Advance(float seconds) {
  since_ += seconds;
  switch (phase_) {
    case Phase::kIdle:
      return 0.0f;
    case Phase::kLeaving:
      if (since_ >= kLeaves) {
        Enter(Phase::kShowing);
      }
      return 0.0f;
    case Phase::kClosing:
      if (since_ >= kCloses) {
        black_from_ = 1.0f;
        Enter(Phase::kReturning);
      }
      return seconds;
    case Phase::kReturning:
      if (since_ >= kReturns) {
        Enter(Phase::kIdle);
      }
      return 0.0f;
    case Phase::kShowing:
      break;
  }
  if (seconds_ >= Current().seconds()) {
    if (shot_ + 1 >= cinematic_.shots_size()) {
      black_from_ = black();
      Enter(Phase::kClosing);
      return seconds;
    }
    Open(shot_ + 1);
    return 0.0f;
  }
  const float passed =
      hurries() ? std::min(seconds * kHurry, hurried_to_ - seconds_) : seconds;
  seconds_ += passed;
  return passed;
}

float Reel::black() const {
  switch (phase_) {
    case Phase::kIdle:
      return 0.0f;
    case Phase::kLeaving:
      return Share(since_, kLeaves);
    case Phase::kClosing:
      return std::max(black_from_, Share(since_, kCloses));
    case Phase::kReturning:
      return black_from_ * (1.0f - Share(since_, kReturns));
    case Phase::kShowing:
      break;
  }
  const cinema::Shot& shot = Current();
  const float in = 1.0f - Share(seconds_, shot.fade_in());
  const float out =
      shot.fade_out() > 0.0f
          ? 1.0f - Share(shot.seconds() - seconds_, shot.fade_out())
          : 0.0f;
  return std::max(in, out);
}

float Reel::framed() const {
  switch (phase_) {
    case Phase::kIdle:
      return 0.0f;
    case Phase::kLeaving:
      return Share(since_, kLeaves);
    case Phase::kReturning:
      return black_from_ * (1.0f - Share(since_, kReturns));
    case Phase::kShowing:
    case Phase::kClosing:
      return 1.0f;
  }
  return 0.0f;
}

const cinema::Line* Reel::line() const {
  if (!showing()) {
    return nullptr;
  }
  const int now = LineAt(Current(), seconds_);
  return now >= 0 ? &Current().lines(now) : nullptr;
}

int Reel::typed() const {
  const int now = LineAt(Current(), seconds_);
  if (now < 0) {
    return 0;
  }
  if (now == read_) {
    return std::numeric_limits<int>::max();
  }
  return static_cast<int>(
      std::floor((seconds_ - Current().lines(now).at()) * kTyping));
}

float Reel::line_shown() const {
  const cinema::Line* now = line();
  if (now == nullptr) {
    return 0.0f;
  }
  const float left = now->at() + now->lasts() - seconds_;
  return Share(left, kGoes) *
         (phase_ == Phase::kClosing ? 1.0f - Share(since_, kCloses) : 1.0f);
}

}  // namespace nanommo
