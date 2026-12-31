#include "client/ui/settings.h"

#include <fstream>
#include <optional>
#include <string>

#include <raylib.h>
#include "gtest/gtest.h"

#include "client/platform/key_table.h"

namespace {
std::string TestPath(const std::string& name) {
  return testing::TempDir() + "settings/" + name;
}

}  // namespace

TEST(Settings, KeepsThemBetweenRuns) {
  const std::string path = TestPath("kept.txtpb");
  nanommo::Settings settings = {
      .sound = {.master = 0.5f, .music = 0.25f, .muted = true},
      .graphics = {.quality = nanommo::Quality::kLow,
                   .resolution = 0.6f,
                   .frame_rate = 30,
                   .density = 2.0f,
                   .by = nanommo::GraphicsSettings::By::kPlayer,
                   .heavy_blows = 0.5f,
                   .full_screen = true},
      .ui = {.scale = 1.25f,
             .minimap_turns = true,
             .compass = false,
             .chat_width = 420.0f,
             .chat_height = 260.0f,
             .chat_times = true,
             .hotbar = {3, 1, 2},
             .language = "ro"},
      .access = {.less_motion = false,
                 .more_contrast = true,
                 .colors = nanommo::looks::ColorSet::kBlueYellow,
                 .read_aloud = true,
                 .read_speed = 1.5f,
                 .read_chat = true},
      .controls = {.camera_speed = 1.5f,
                   .tilt_turned = true,
                   .run_stays = true,
                   .walk_stays = true}};
  settings.controls.keys.Give(nanommo::Action::kBag, KEY_M);
  settings.controls.keys.Give(nanommo::Action::kJump, KEY_I);
  settings.controls.keys.Give(nanommo::Action::kWalkLeft, KEY_LEFT);
  ASSERT_TRUE(nanommo::SaveSettings(path, settings).ok());
  const absl::Status again = nanommo::SaveSettings(path, settings);
  ASSERT_TRUE(again.ok()) << again;

  const absl::StatusOr<nanommo::Settings> loaded = nanommo::LoadSettings(path);
  ASSERT_TRUE(loaded.ok()) << loaded.status();
  EXPECT_EQ(*loaded, settings);
}

TEST(Settings, KeepsAnOlderHotbarApartUntilItIsConverted) {
  const std::string path = TestPath("nine.txtpb");
  MakeDirectory(GetDirectoryPath(path.c_str()));
  std::ofstream(path) << "ui { hotbar: [4, 0, 5] }";
  absl::StatusOr<nanommo::Settings> loaded = nanommo::LoadSettings(path);
  ASSERT_TRUE(loaded.ok()) << loaded.status();
  EXPECT_TRUE(loaded->ui.hotbar.empty());
  EXPECT_EQ(loaded->ui.hotbar_of_nine, (std::vector<uint32_t>{4, 0, 5}));

  loaded->ui.hotbar = {1, 4, 0, 5};
  loaded->ui.hotbar_of_nine.clear();
  ASSERT_TRUE(nanommo::SaveSettings(path, *loaded).ok());
  EXPECT_EQ(*nanommo::LoadSettings(path), *loaded);
}

TEST(Settings, TakesTheDefaultsForWhatTheFileLeavesOut) {
  EXPECT_EQ(*nanommo::LoadSettings(TestPath("missing.txtpb")),
            nanommo::Settings());

  const std::string path = TestPath("music.txtpb");
  MakeDirectory(GetDirectoryPath(path.c_str()));
  std::ofstream(path) << "sound { music: 0.25 }";
  const absl::StatusOr<nanommo::Settings> loaded = nanommo::LoadSettings(path);
  ASSERT_TRUE(loaded.ok()) << loaded.status();
  EXPECT_EQ(loaded->sound.music, 0.25f);
  EXPECT_EQ(loaded->sound.master, nanommo::SoundSettings().master);
  EXPECT_EQ(loaded->graphics, nanommo::GraphicsSettings());
  EXPECT_EQ(loaded->ui, nanommo::InterfaceSettings());

  std::ofstream(path) << "sound { musik: 0.25 }";
  EXPECT_FALSE(nanommo::LoadSettings(path).ok());
}

TEST(Settings, KeepsWhetherTheSystemDecides) {
  const std::string path = TestPath("system.txtpb");
  ASSERT_TRUE(nanommo::SaveSettings(path, nanommo::Settings()).ok());
  EXPECT_EQ(nanommo::LoadSettings(path)->access.less_motion, std::nullopt);

  std::ofstream(path) << "access { less_motion: true }";
  EXPECT_EQ(nanommo::LoadSettings(path)->access.less_motion, true);
}

TEST(Settings, SkipsTheSwitchesOfAnOlderFile) {
  const std::string path = TestPath("switches.txtpb");
  MakeDirectory(GetDirectoryPath(path.c_str()));
  std::ofstream(path) << "graphics { bloom: false antialias: true "
                         "day_night: false weather: false shadows: false "
                         "light_shafts: true soft_light: true heavy_blows: 0.5 "
                         "reflections: true grass: GRASS_MEDIUM "
                         "style: \"print\" poses: POSES_ON_TWOS } "
                         "ui { nameplates { npcs: true health: false "
                         "levels: true guilds: true } }";

  const absl::StatusOr<nanommo::Settings> loaded = nanommo::LoadSettings(path);

  ASSERT_TRUE(loaded.ok()) << loaded.status();
  EXPECT_EQ(loaded->graphics.quality, nanommo::GraphicsSettings().quality);
  EXPECT_EQ(loaded->graphics.heavy_blows, 0.5f);
  EXPECT_TRUE(loaded->ui.nameplates.npcs);
}

TEST(Settings, KnowsWhoseChoiceTheGraphicsAre) {
  using By = nanommo::GraphicsSettings::By;
  const std::string path = TestPath("graphics.txtpb");
  nanommo::Settings settings;
  ASSERT_TRUE(nanommo::SaveSettings(path, settings).ok());
  EXPECT_EQ(nanommo::LoadSettings(path)->graphics.by, By::kNobody);

  settings.graphics.quality = nanommo::Quality::kMedium;
  settings.graphics.by = By::kClient;
  ASSERT_TRUE(nanommo::SaveSettings(path, settings).ok());
  EXPECT_EQ(nanommo::LoadSettings(path)->graphics, settings.graphics);

  std::ofstream(path) << "graphics { quality: QUALITY_LOW }";
  EXPECT_EQ(nanommo::LoadSettings(path)->graphics.by, By::kPlayer);
}

TEST(Settings, TakesTheNearestResolutionAndFrameRate) {
  const std::string path = TestPath("resolution.txtpb");
  MakeDirectory(GetDirectoryPath(path.c_str()));
  std::ofstream(path) << "graphics { resolution: 0.63 frame_rate: 1000 }";
  absl::StatusOr<nanommo::Settings> loaded = nanommo::LoadSettings(path);
  ASSERT_TRUE(loaded.ok()) << loaded.status();
  EXPECT_EQ(loaded->graphics.resolution, 0.6f);
  EXPECT_EQ(loaded->graphics.frame_rate, 60);

  std::ofstream(path) << "graphics { resolution: -3 frame_rate: 0 }";
  loaded = nanommo::LoadSettings(path);
  EXPECT_EQ(loaded->graphics.resolution, 0.5f);
  EXPECT_EQ(loaded->graphics.frame_rate, 30);
}

TEST(Settings, SkipsALookThatAnOldFileKept) {
  const std::string path = TestPath("look.txtpb");
  MakeDirectory(GetDirectoryPath(path.c_str()));
  for (const char* look : {"LOOK_WOODCUT", "LOOK_WINE_AND_GOLD", "7"}) {
    std::ofstream(path) << "ui { scale: 1.25 look: " << look
                        << " minimap: false }";
    const absl::StatusOr<nanommo::Settings> loaded =
        nanommo::LoadSettings(path);
    ASSERT_TRUE(loaded.ok()) << loaded.status();
    EXPECT_EQ(loaded->ui.scale, 1.25f);
    EXPECT_FALSE(loaded->ui.minimap);
  }
  std::ofstream(path) << "ui { loook: LOOK_WOODCUT }";
  EXPECT_FALSE(nanommo::LoadSettings(path).ok());
}

TEST(Settings, KeepsTheVolumesBetweenNothingAndFull) {
  const std::string path = TestPath("loud.txtpb");
  MakeDirectory(GetDirectoryPath(path.c_str()));
  std::ofstream(path) << "sound { master: 5 music: -1 }";
  const absl::StatusOr<nanommo::Settings> loaded = nanommo::LoadSettings(path);
  ASSERT_TRUE(loaded.ok()) << loaded.status();
  EXPECT_EQ(loaded->sound.master, 1.0f);
  EXPECT_EQ(loaded->sound.music, 0.0f);

  std::ofstream(path) << "sound { music: nan }";
  const absl::StatusOr<nanommo::Settings> odd = nanommo::LoadSettings(path);
  ASSERT_TRUE(odd.ok()) << odd.status();
  EXPECT_EQ(odd->sound.music, nanommo::SoundSettings().music);
}

TEST(Settings, KeepsTheCameraWithinItsSpeeds) {
  const std::string path = TestPath("camera.txtpb");
  MakeDirectory(GetDirectoryPath(path.c_str()));
  const auto loaded = [&path](const char* speed) {
    std::ofstream(path) << "controls { camera_speed: " << speed << " }";
    return nanommo::LoadSettings(path)->controls.camera_speed;
  };
  EXPECT_EQ(loaded("0"), nanommo::kSlowestCamera);
  EXPECT_EQ(loaded("50"), nanommo::kFastestCamera);
  EXPECT_EQ(loaded("nan"), nanommo::ControlSettings().camera_speed);
}

TEST(Settings, KeepsAKeyForEachActionWithAFileThatRepeatsOne) {
  const std::string path = TestPath("keys.txtpb");
  MakeDirectory(GetDirectoryPath(path.c_str()));
  std::ofstream(path) << "controls { keys { key: 'bag' value: 66 }"
                         " keys { key: 'map' value: 66 }"
                         " keys { key: 'jump' value: 256 }"
                         " keys { key: 'fly' value: 74 } }";
  const absl::StatusOr<nanommo::Settings> loaded = nanommo::LoadSettings(path);
  ASSERT_TRUE(loaded.ok()) << loaded.status();
  const nanommo::KeyTable& keys = loaded->controls.keys;
  EXPECT_NE(keys.Of(nanommo::Action::kBag), keys.Of(nanommo::Action::kMap));
  EXPECT_EQ(keys.Of(nanommo::Action::kJump), KEY_SPACE);
  EXPECT_EQ(keys.ActionOf(KEY_J), std::nullopt);
}

TEST(Settings, KeepsTheLastAddressALoginSucceededAt) {
  const std::string path = TestPath("servers.txtpb");
  ASSERT_TRUE(nanommo::SaveSettings(path, nanommo::Settings()).ok());
  EXPECT_EQ(nanommo::LoadSettings(path)->servers.last, "");

  nanommo::Settings settings;
  settings.servers.last = "play.example.com:7800";
  ASSERT_TRUE(nanommo::SaveSettings(path, settings).ok());
  const absl::StatusOr<nanommo::Settings> loaded = nanommo::LoadSettings(path);
  ASSERT_TRUE(loaded.ok()) << loaded.status();
  EXPECT_EQ(loaded->servers.last, "play.example.com:7800");
}

TEST(Settings, KeepsThatThePrologueHasPlayed) {
  const std::string path = TestPath("prologue.txtpb");
  nanommo::Settings settings;
  ASSERT_TRUE(nanommo::SaveSettings(path, settings).ok());
  EXPECT_FALSE(nanommo::LoadSettings(path)->prologue_seen);
  settings.prologue_seen = true;
  ASSERT_TRUE(nanommo::SaveSettings(path, settings).ok());
  EXPECT_TRUE(nanommo::LoadSettings(path)->prologue_seen);
}

TEST(Settings, KeepsWhoPlayedLastAndWhere) {
  const std::string path = TestPath("played.txtpb");
  nanommo::Settings settings;
  settings.servers.username = "adrian";
  settings.servers.world = "Ember";
  settings.servers.character = 11;
  ASSERT_TRUE(nanommo::SaveSettings(path, settings).ok());
  const absl::StatusOr<nanommo::Settings> loaded = nanommo::LoadSettings(path);
  ASSERT_TRUE(loaded.ok()) << loaded.status();
  EXPECT_EQ(loaded->servers, settings.servers);
}
