#include "client/render/targets.h"

#include <raylib.h>
#include <rlgl.h>

namespace nanommo {

namespace {

RenderTexture2D LoadTarget(int width, int height, int format) {
  RenderTexture2D target{};
  target.id = rlLoadFramebuffer();
  target.texture = {.id = rlLoadTexture(nullptr, width, height, format, 1),
                    .width = width,
                    .height = height,
                    .mipmaps = 1,
                    .format = format};
  rlFramebufferAttach(target.id, target.texture.id,
                      RL_ATTACHMENT_COLOR_CHANNEL0, RL_ATTACHMENT_TEXTURE2D, 0);
  return target;
}

}  // namespace

RenderTexture2D LoadPicture(int width, int height) {
  return LoadTarget(width, height, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
}

RenderTexture2D LoadFrame(int width, int height, FrameDepth depth) {
  RenderTexture2D frame =
      LoadTarget(width, height, PIXELFORMAT_UNCOMPRESSED_R16G16B16A16);
  if (depth == FrameDepth::kNone) {
    return frame;
  }
  const bool sampled = depth == FrameDepth::kTexture;
  frame.depth = {.id = rlLoadTextureDepth(width, height, !sampled),
                 .width = width,
                 .height = height};
  rlFramebufferAttach(
      frame.id, frame.depth.id, RL_ATTACHMENT_DEPTH,
      sampled ? RL_ATTACHMENT_TEXTURE2D : RL_ATTACHMENT_RENDERBUFFER, 0);
  return frame;
}

int TargetHeight() {
  return rlGetActiveFramebuffer() != 0 ? rlGetFramebufferHeight()
                                       : GetRenderHeight();
}

}  // namespace nanommo
