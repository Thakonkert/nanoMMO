#include "client/platform/mouse_buttons.h"

#include <algorithm>
#include <vector>

#ifndef __ANDROID__
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include "absl/base/no_destructor.h"
#endif

namespace nanommo {

std::vector<MouseButtons::Change> MouseButtons::Next() {
  std::vector<Change> now;
  while (
      !waiting_.empty() &&
      !std::ranges::contains(now, waiting_.front().button, &Change::button)) {
    now.push_back(waiting_.front());
    waiting_.pop_front();
  }
  return now;
}

#ifdef __ANDROID__
void HoldMouseButtons() {}
void PassMouseButtons() {}
#else
namespace {

struct Held {
  MouseButtons buttons;
  GLFWmousebuttonfun raylib = nullptr;
};

// GLFW's callbacks are plain functions.
Held& State() {
  static absl::NoDestructor<Held> held;
  return *held;
}

void Take(GLFWwindow* /*window*/, int button, int action, int mods) {
  State().buttons.Take({.button = button, .action = action, .mods = mods});
}

}  // namespace

void HoldMouseButtons() {
  State() = {.raylib =
                 glfwSetMouseButtonCallback(glfwGetCurrentContext(), Take)};
}

void PassMouseButtons() {
  Held& held = State();
  if (held.raylib == nullptr) {
    return;
  }
  for (const MouseButtons::Change& change : held.buttons.Next()) {
    held.raylib(glfwGetCurrentContext(), change.button, change.action,
                change.mods);
  }
}
#endif

}  // namespace nanommo
