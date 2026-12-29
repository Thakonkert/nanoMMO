#ifndef NANOMMO_CLIENT_CINEMATICS_SHOT_VIEW_H_
#define NANOMMO_CLIENT_CINEMATICS_SHOT_VIEW_H_

#include <cstdint>
#include <optional>
#include <vector>

#include <raylib.h>
#include "absl/status/status.h"

#include "client/cinematics/stage.h"
#include "client/figures/animator.h"
#include "client/render/camera.h"
#include "client/render/renderer.h"
#include "client/render/standing_glass.h"
#include "client/scenery/lobby.h"
#include "common/content/content.h"
#include "common/content/film.pb.h"
#include "common/protocol/nanommo.pb.h"
#include "common/terrain/terrain.h"

namespace nanommo::cinema {

/// What a shot is drawn with. The renderer has the shot's land, and all of them
/// outlive the ShotView.
struct Studio {
  Renderer& renderer;
  Animator& animator;
  StandingGlass& glass;
  const Terrain& terrain;
};

/// Checks what a shot names of the renderer and the land, such as weather and
/// fireworks.
absl::Status CheckScene(const Shot& shot, const Content& content,
                        Renderer& renderer);

/// Puts `player` in place of the players with Player.you.
void Dress(const protocol::Player& player, const Content& content, Shot& shot);

/// The figures, the camera, the sky and the effects of a shot, frame by frame.
/// Places are around the middle of the land.
///
/// ```
///   Advance() --> Clock --> Stage --> Animator --> set_figures()
///                   |                    |
///                   |                    +--> Follow, Portrait --+
///                   +--> CameraAt() -----------------------------+--> camera
///                   +--> sky, patches, fireworks, StandingGlass
/// ```
class ShotView {
 public:
  ShotView(Shot shot, const Content& content, Studio studio);
  ~ShotView();

  ShotView(const ShotView&) = delete;
  ShotView& operator=(const ShotView&) = delete;

  /// The room that the shot is in, for one with `lobby`. Outlives the view.
  void set_lobby(const Lobby* lobby, uint32_t faction);

  /// Film time.
  void Advance(float seconds) { moved_ = clock_.Advance(seconds); }

  /// Hands the scene of the clock's time to the renderer. `tall` takes the
  /// camera for portrait video. The look and the place are those of the wires,
  /// see StandingGlass::Update().
  void Update(bool tall, WireLook own = WireLook::kPicture, Vector2 here = {});

  const Shot& shot() const { return shot_; }
  const Clock& clock() const { return clock_; }
  /// Game time of the last Advance().
  float moved() const { return moved_; }
  /// Unset in a shot with the land's default sky.
  std::optional<protocol::Sky> sky() const;

 private:
  /// Launches the shot's fireworks as their time comes.
  class Pyrotechnician {
   public:
    Pyrotechnician(const Shot& shot, const Terrain& terrain)
        : shot_(shot), terrain_(terrain), lit_(shot.fireworks_size(), false) {}

    void Update(float game, Vector3 eye, Fireworks& fireworks);

   private:
    Rocket RocketOf(int i, float age, Vector3 eye) const;

    const Shot& shot_;
    const Terrain& terrain_;
    std::vector<bool> lit_;
  };

  std::vector<Figure> Figures();
  float HeightOf(const Figure& figure) const;
  Camera3D CameraOf(const std::vector<Figure>& figures, bool tall);
  /// Moves the camera of the game on by a frame.
  void Follow(const std::vector<Figure>& figures);
  Camera3D Close(const std::vector<Figure>& figures, bool tall);
  void TouchTerminal(WireLook own, Vector2 here);

  Shot shot_;
  const Content& content_;
  Studio studio_;
  int land_;
  protocol::Weather weather_ = protocol::WEATHER_CLEAR;
  Clock clock_;
  Stage stage_;
  Pyrotechnician pyrotechnician_;
  const Lobby* lobby_ = nullptr;
  uint32_t lobby_faction_ = 0;
  /// Of a shot with `follow`.
  FollowCamera follows_;
  /// Radians. Of the figure in a portrait, as it faced at first.
  std::optional<float> faced_;
  bool touched_ = false;
  float moved_ = 0.0f;
};

}  // namespace nanommo::cinema

#endif  // NANOMMO_CLIENT_CINEMATICS_SHOT_VIEW_H_
