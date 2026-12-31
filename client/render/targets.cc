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

void AddDepth(RenderTexture2D& target, bool sampled) {
  const int width = target.texture.width;
  const int height = target.texture.height;
  target.depth = {.id = rlLoadTextureDepth(width, height, !sampled),
                  .width = width,
                  .height = height,
                  .mipmaps = 1};
  rlFramebufferAttach(
      target.id, target.depth.id, RL_ATTACHMENT_DEPTH,
      sampled ? RL_ATTACHMENT_TEXTURE2D : RL_ATTACHMENT_RENDERBUFFER, 0);
}

}  // namespace

RenderTexture2D LoadPicture(int width, int height) {
  return LoadTarget(width, height, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
}

RenderTexture2D LoadPictureWithDepth(int width, int height) {
  RenderTexture2D picture = LoadPicture(width, height);
  AddDepth(picture, true);
  SetTextureFilter(picture.texture, TEXTURE_FILTER_BILINEAR);
  SetTextureWrap(picture.texture, TEXTURE_WRAP_CLAMP);
  SetTextureWrap(picture.depth, TEXTURE_WRAP_CLAMP);
  return picture;
}

RenderTexture2D LoadFrame(int width, int height, FrameDepth depth) {
  RenderTexture2D frame =
      LoadTarget(width, height, PIXELFORMAT_UNCOMPRESSED_R16G16B16A16);
  if (depth != FrameDepth::kNone) {
    AddDepth(frame, depth == FrameDepth::kTexture);
  }
  return frame;
}

int TargetHeight() {
  return rlGetActiveFramebuffer() != 0 ? rlGetFramebufferHeight()
                                       : GetRenderHeight();
}

}  // namespace nanommo
