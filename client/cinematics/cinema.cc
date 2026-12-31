#include "client/cinematics/cinema.h"

#include <utility>

#include "absl/strings/str_cat.h"

#include "client/cinematics/stage.h"
#include "common/terrain/lands.h"

namespace nanommo {

absl::Status Cinema::Start(cinematics::Cinematic cinematic,
                           const Content& content, const Terrain& terrain,
                           const protocol::Player* you) {
  for (cinema::Shot& shot : *cinematic.mutable_shots()) {
    if (const absl::Status known = cinema::CheckScene(shot, content, renderer_);
        !known.ok()) {
      return absl::Status(known.code(),
                          absl::StrCat(cinematic.name(), ", ", shot.id(), ", ",
                                       known.message()));
    }
    if (you != nullptr) {
      cinema::Dress(*you, content, shot);
    }
  }
  Stop();
  content_ = &content;
  terrain_ = &terrain;
  reel_.Start(std::move(cinematic));
  return absl::OkStatus();
}

void Cinema::JumpTo(int shot) {
  reel_.JumpTo(shot);
  view_.reset();
}

void Cinema::Stop() {
  reel_.Stop();
  if (showing()) {
    Clear();
  }
  animator_.reset();
}

void Cinema::Clear() {
  view_.reset();
  renderer_.Empty();
  renderer_.set_gates();
  renderer_.set_drops({});
  renderer_.set_destination(std::nullopt);
  renderer_.set_flag(std::nullopt);
  renderer_.set_target(0);
  renderer_.set_telegraphs({});
  if (!glass_.idle()) {
    glass_ = {};
    renderer_.wires().Reset();
  }
}

cinema::ShotView& Cinema::Open(int shot) {
  Clear();
  if (!animator_) {
    animator_.emplace(*content_);
  }
  animator_->Forget();
  const bool battle = cinema::HasBattle(reel_.cinematic().shots(shot));
  animator_->set_battle(battle);
  renderer_.set_battle(battle);
  renderer_.set_arrivals(false);
  shot_ = shot;
  return view_.emplace(reel_.cinematic().shots(shot), *content_,
                       cinema::Studio{.renderer = renderer_,
                                      .animator = *animator_,
                                      .glass = glass_,
                                      .terrain = *terrain_});
}

void Cinema::Update(float seconds, bool tall, WireLook own, Vector2 here) {
  const float passed = reel_.Advance(seconds);
  if (!reel_.showing()) {
    if (showing()) {
      Clear();
      animator_.reset();
    }
    return;
  }
  cinema::ShotView& view =
      view_ && shot_ == reel_.shot() ? *view_ : Open(reel_.shot());
  view.Advance(passed);
  view.Update(tall, own, here);
}

}  // namespace nanommo
