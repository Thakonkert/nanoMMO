#include "client/cinematics/cinema.h"

#include <algorithm>
#include <cstdint>
#include <memory>
#include <string>
#include <utility>

#include <raylib.h>
#include "absl/status/statusor.h"
#include "gtest/gtest.h"

#include "client/platform/window.h"
#include "client/render/renderer.h"
#include "client/render/standing_glass.h"
#include "common/content/cinematics.h"
#include "common/content/content.h"
#include "common/content/figures.h"
#include "common/content/world.h"
#include "common/terrain/terrain.h"

namespace nanommo {
namespace {

bool Has(const std::string& text, const std::string& part) {
  return text.contains(part);
}

constexpr float kFrame = 1.0f / 30.0f;

cinematics::Cinematic Parsed(const std::string& shots) {
  return ParseCinematics(
             "cinematics { id: 1 name: \"Dawn\" land: \"Meadows\" "
             "done: 1 " +
             shots + " }")
      ->at(1);
}

class CinemaTest : public ::testing::Test {
 protected:
  void SetUp() override {
    absl::StatusOr<std::unique_ptr<Window>> window =
        Window::Create("test", 64, 64, Window::Visibility::kHidden);
    ASSERT_TRUE(window.ok());
    window_ = *std::move(window);
    content_ = *ReadContent(NANOMMO_CONTENT);
    terrain_ = std::make_unique<Terrain>(1, ShapeOf(content_.world, 0));
    renderer_ = std::make_unique<Renderer>(content_);
    renderer_->set_terrain(*terrain_, 0);
    cinema_ = std::make_unique<Cinema>(*renderer_, glass_);
    you_.set_id(77);
    you_.set_name("alice");
    you_.set_weapon(1);
    you_.mutable_looks()->set_hair(3);
  }

  void Run(float seconds) {
    for (float time = 0.0f; time < seconds; time += kFrame) {
      cinema_->Update(kFrame, false, WireLook::kPicture, {});
    }
  }

  std::unique_ptr<Window> window_;
  Content content_;
  std::unique_ptr<Terrain> terrain_;
  std::unique_ptr<Renderer> renderer_;
  StandingGlass glass_;
  std::unique_ptr<Cinema> cinema_;
  protocol::Player you_;
};

TEST_F(CinemaTest, TakesTheRendererAndGivesItBack) {
  ASSERT_TRUE(cinema_
                  ->Start(Parsed("shots { portrait { npc: 1 } seconds: 1 "
                                 "npcs { kind: 3 at { x: 4 z: 5 } } } "
                                 "shots { portrait { player: 1 } seconds: 1 "
                                 "players { id: 1 at { x: 9 z: 5 } "
                                 "you: true } }"),
                          content_, *terrain_, &you_)
                  .ok());
  Run(Reel::kLeaves / 2);
  EXPECT_TRUE(cinema_->playing());
  EXPECT_FALSE(cinema_->showing());

  Run(Reel::kLeaves / 2 + 0.3f);
  ASSERT_TRUE(cinema_->showing());
  ASSERT_EQ(renderer_->figures().size(), 1u);
  EXPECT_TRUE(renderer_->figures()[0].npc);
  EXPECT_NEAR(renderer_->camera().target.x, 4.0f, 1.0f);

  Run(1.0f);
  EXPECT_EQ(cinema_->reel().shot(), 1);
  ASSERT_EQ(renderer_->figures().size(), 1u);
  EXPECT_FALSE(renderer_->figures()[0].npc);
  EXPECT_EQ(renderer_->figures()[0].name, "alice");
  EXPECT_NEAR(renderer_->camera().target.x, 9.0f, 1.0f);

  Run(1.0f + Reel::kCloses);
  EXPECT_FALSE(cinema_->showing());
  EXPECT_FALSE(cinema_->playing());
  EXPECT_FALSE(cinema_->idle());
  EXPECT_TRUE(renderer_->figures().empty());
  Run(Reel::kReturns);
  EXPECT_TRUE(cinema_->idle());
}

TEST_F(CinemaTest, EachPartOfAPlayerLooksLikeThem) {
  const cinematics::Cinematic twice = Parsed(
      "shots { portrait { player: 1 } seconds: 1 "
      "players { id: 1 at { x: 9 z: 5 } you: true } "
      "players { id: 2 at { x: 9 z: 7 } you: true } }");
  for (const bool chosen : {false, true}) {
    if (chosen) {
      you_.mutable_looks()->set_hair(3);
    } else {
      you_.clear_looks();
    }
    ASSERT_TRUE(cinema_->Start(twice, content_, *terrain_, &you_).ok());
    Run(Reel::kLeaves + 0.3f);
    const Features derived = FeaturesOf(content_.figures, you_.id());
    ASSERT_EQ(renderer_->figures().size(), 2u);
    for (const Figure& figure : renderer_->figures()) {
      ASSERT_TRUE(figure.features.has_value());
      const Features& features = *figure.features;
      EXPECT_EQ(features.hair, chosen ? 3 : derived.hair);
      EXPECT_EQ(features.build,
                chosen ? 0 : you_.id() % content_.rig.builds_by_id());
      EXPECT_EQ(features.shirt, you_.id() - 1);
      EXPECT_EQ(FaceOf(content_.figures, features, figure.id),
                FaceOf(content_.figures, {}, you_.id()));
    }
    cinema_->Stop();
  }
}

TEST_F(CinemaTest, RefusesAShotThatTheLandCannotShow) {
  const absl::Status started =
      cinema_->Start(Parsed("shots { id: \"mill\" "
                            "orbit { radius: 5 up: 2 to: 90 } seconds: 1 "
                            "sky { weather: \"FROGS\" } }"),
                     content_, *terrain_, &you_);
  EXPECT_FALSE(started.ok());
  EXPECT_PRED2(Has, std::string(started.message()), "mill");
  EXPECT_TRUE(cinema_->idle());
}

TEST_F(CinemaTest, StopsAtOnceForALandThatThePlayerLeaves) {
  ASSERT_TRUE(cinema_
                  ->Start(Parsed("shots { orbit { radius: 5 up: 2 to: 90 } "
                                 "seconds: 9 touch { at: 0.1 terminal: 1 } }"),
                          content_, *terrain_, nullptr)
                  .ok());
  Run(Reel::kLeaves + 0.5f);
  ASSERT_TRUE(cinema_->showing());
  EXPECT_FALSE(glass_.idle());
  cinema_->Stop();
  EXPECT_TRUE(cinema_->idle());
  EXPECT_FALSE(cinema_->showing());
  EXPECT_TRUE(glass_.idle());
}

}  // namespace
}  // namespace nanommo
