#include "client/sound/jukebox.h"

#include <cstddef>
#include <cstdint>
#include <filesystem>  // NOLINT(build/c++17)
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "gtest/gtest.h"

#include "client/sound/audio.h"
#include "common/content/content.h"
#include "common/content/world.pb.h"

namespace {
using nanommo::Jukebox;
using Cue = nanommo::Jukebox::Cue;

}  // namespace

TEST(Jukebox, FadesInRestsBetweenPlaysAndFadesOut) {
  Jukebox jukebox;
  EXPECT_EQ(jukebox.Update(0.0f, {.in_world = true}), Cue::kStart);
  jukebox.Update(1.5f, {.in_world = true, .playing = true});
  EXPECT_FLOAT_EQ(jukebox.volume(), 0.5f);
  jukebox.Update(10.0f, {.in_world = true, .playing = true});
  EXPECT_FLOAT_EQ(jukebox.volume(), 1.0f);

  EXPECT_EQ(jukebox.Update(1.0f, {.in_world = true}), Cue::kNothing);
  EXPECT_EQ(jukebox.Update(Jukebox::kRest - 2.0f, {.in_world = true}),
            Cue::kNothing);
  EXPECT_EQ(jukebox.Update(1.0f, {.in_world = true}), Cue::kStart);

  jukebox.Update(10.0f, {.in_world = true, .playing = true});
  EXPECT_EQ(jukebox.Update(0.75f, {.playing = true}), Cue::kNothing);
  EXPECT_FLOAT_EQ(jukebox.volume(), 0.5f);
  EXPECT_EQ(jukebox.Update(0.75f, {.playing = true}), Cue::kStop);
}

TEST(Jukebox, CrossfadesOnceThePlayerHasSettledInAnotherPlace) {
  constexpr Jukebox::Now kHere = {.in_world = true, .playing = true};
  constexpr Jukebox::Now kElsewhere = {
      .in_world = true, .playing = true, .fits = false};
  Jukebox jukebox;
  jukebox.Update(0.0f, {.in_world = true});
  jukebox.Update(10.0f, kHere);

  EXPECT_EQ(jukebox.Update(Jukebox::kSettle - 1.0f, kElsewhere), Cue::kNothing);
  EXPECT_EQ(jukebox.Update(1.0f, kHere), Cue::kNothing);
  EXPECT_EQ(jukebox.Update(Jukebox::kSettle - 1.0f, kElsewhere), Cue::kNothing);
  EXPECT_FLOAT_EQ(jukebox.volume(), 1.0f);
  EXPECT_EQ(jukebox.Update(1.0f, kElsewhere), Cue::kChange);
  EXPECT_FLOAT_EQ(jukebox.volume(), 0.0f);
  EXPECT_FLOAT_EQ(jukebox.leaving(), 1.0f);

  jukebox.Update(1.5f, kHere);
  EXPECT_FLOAT_EQ(jukebox.volume(), 0.5f);
  EXPECT_FLOAT_EQ(jukebox.leaving(), 1.0f - 1.5f / Jukebox::kCrossfade);
  jukebox.Update(Jukebox::kCrossfade, kHere);
  EXPECT_FLOAT_EQ(jukebox.leaving(), 0.0f);
}

TEST(Jukebox, FadesTheSongBeforeWhileTheNextIsFetched) {
  Jukebox jukebox;
  jukebox.Update(0.0f, {.in_world = true});
  jukebox.Update(10.0f, {.in_world = true, .playing = true});
  EXPECT_EQ(jukebox.Update(Jukebox::kSettle,
                           {.in_world = true, .playing = true, .fits = false}),
            Cue::kChange);
  EXPECT_EQ(jukebox.Update(Jukebox::kCrossfade,
                           {.in_world = true, .coming = true, .fits = false}),
            Cue::kNothing);
  EXPECT_FLOAT_EQ(jukebox.leaving(), 0.0f);
}

TEST(Programs, KeepToTheSongsOfTheLandAndOfAWarInOpenLands) {
  const std::vector<std::string> files = {"music/calm.ogg", "music/crypt.ogg",
                                          "music/drums.ogg", "music/walk.ogg"};
  nanommo::world::World world;
  world.add_war_songs("drums");
  nanommo::world::Land& meadows = *world.add_lands();
  meadows.add_songs("calm");
  meadows.add_songs("walk");
  meadows.add_songs("missing");
  nanommo::world::Land& crypt = *world.add_lands();
  crypt.set_dungeon(true);
  crypt.add_songs("crypt");
  world.add_lands();
  nanommo::Programs programs(files, world, 3);

  std::set<std::optional<size_t>> heard;
  for (int i = 0; i < 6; ++i) {
    heard.insert(programs.Next(0, false));
    EXPECT_EQ(programs.Next(0, true), 2u);
    EXPECT_EQ(programs.Next(1, true), 1u);
  }
  EXPECT_EQ(heard, (std::set<std::optional<size_t>>{0, 3}));
  EXPECT_TRUE(programs.Has(0, false, 3));
  EXPECT_FALSE(programs.Has(0, true, 3));
  EXPECT_TRUE(programs.Has(2, false, 1));
}

TEST(Programs, HaveAFileForEachSongInTheContent) {
  const nanommo::Content content = *nanommo::ReadContent(NANOMMO_CONTENT);
  const nanommo::world::World& world = content.world;
  std::set<std::string> songs(world.war_songs().begin(),
                              world.war_songs().end());
  for (const nanommo::world::Land& land : world.lands()) {
    EXPECT_FALSE(land.songs().empty()) << land.name();
    songs.insert(land.songs().begin(), land.songs().end());
  }
  std::set<std::string> files;
  for (const std::string& file : nanommo::Songs()) {
    files.insert(std::filesystem::path(file).stem().string());
  }
  EXPECT_EQ(songs, files);
}

TEST(Playlist, PlaysEachSongOnceARoundAndNoneTwiceInARow) {
  for (uint32_t seed = 0; seed < 50; ++seed) {
    nanommo::Playlist playlist(5, seed);
    size_t last = 5;
    for (int round = 0; round < 4; ++round) {
      std::set<size_t> heard;
      for (int i = 0; i < 5; ++i) {
        const size_t song = playlist.Next();
        EXPECT_NE(song, last);
        heard.insert(song);
        last = song;
      }
      EXPECT_EQ(heard, (std::set<size_t>{0, 1, 2, 3, 4}));
    }
  }
}

TEST(Playlist, PlaysAnOnlySongAgain) {
  nanommo::Playlist playlist(1, 7);
  EXPECT_EQ(playlist.Next(), 0u);
  EXPECT_EQ(playlist.Next(), 0u);
}
