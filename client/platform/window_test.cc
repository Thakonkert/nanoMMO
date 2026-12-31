#include "client/platform/window.h"

#include <cstdarg>
#include <cstdio>
#include <string>

#include <raylib.h>
#include <rlgl.h>
#include "gtest/gtest.h"

namespace {

std::string& Said() {
  static std::string said;
  return said;
}

void Listen(int /*level*/, const char* format, va_list arguments) {
  char line[256];
  std::vsnprintf(line, sizeof(line), format, arguments);
  Said() += line;
}

TEST(Window, OpensWithoutOpenGlErrors) {
  const auto window = nanommo::Window::Create(
      "test", 64, 64, nanommo::Window::Visibility::kHidden);
  ASSERT_TRUE(window.ok());
  SetTraceLogCallback(Listen);
  rlCheckErrors();
  SetTraceLogCallback(nullptr);
  EXPECT_EQ(Said(), "");
}

TEST(Window, AnEmptyBatchKeepsItsBuffer) {
  const auto window = nanommo::Window::Create(
      "test", 64, 64, nanommo::Window::Visibility::kHidden);
  ASSERT_TRUE(window.ok());
  rlRenderBatch batch = rlLoadRenderBatch(4, 16);
  rlSetRenderBatchActive(&batch);
  rlDrawRenderBatchActive();
  rlDrawRenderBatchActive();
  EXPECT_EQ(batch.currentBuffer, 0);
  DrawRectangle(0, 0, 8, 8, WHITE);
  rlDrawRenderBatchActive();
  EXPECT_EQ(batch.currentBuffer, 1);
  rlSetRenderBatchActive(nullptr);
  rlUnloadRenderBatch(batch);
}

}  // namespace
