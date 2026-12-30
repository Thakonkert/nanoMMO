#ifndef NANOMMO_CLIENT_PLATFORM_MOUSE_BUTTONS_H_
#define NANOMMO_CLIENT_PLATFORM_MOUSE_BUTTONS_H_

#include <deque>
#include <vector>

namespace nanommo {

/// Holds back the release of a button pressed in the same frame.
///
/// raylib compares the buttons of two frames, and ImGui reads raylib. A tap on
/// a trackpad presses and releases within one frame, which both miss.
///
/// ```
///   GLFW   press, release |                 |
///   Next() press          | release         |
///   raylib IsPressed()    | IsReleased()    |
///          frame 1        | frame 2         |
/// ```
class MouseButtons {
 public:
  /// As GLFW has it.
  struct Change {
    int button = 0;
    int action = 0;
    int mods = 0;

    bool operator==(const Change&) const = default;
  };

  void Take(const Change& change) { waiting_.push_back(change); }

  /// The changes for this frame, at most one for each button. Oldest first.
  std::vector<Change> Next();

 private:
  std::deque<Change> waiting_;
};

/// Puts a MouseButtons between GLFW and raylib. Needs the window. No-op on
/// Android, which has touches instead.
void HoldMouseButtons();

/// Once per frame, after raylib's poll of the events.
void PassMouseButtons();

}  // namespace nanommo

#endif  // NANOMMO_CLIENT_PLATFORM_MOUSE_BUTTONS_H_
