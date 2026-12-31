#include "client/render/finish.h"

#include <algorithm>
#include <array>
#include <cmath>

#include <raylib.h>
#include <raymath.h>
#include <rlgl.h>

#include "client/render/style.h"
#include "client/scenery/far_land.h"

namespace nanommo {

void ShadeFinish(Shader shader, const RenderTexture2D& frame,
                 const Camera3D& camera, const Atmosphere& atmosphere,
                 float line_width, float aloft) {
  const auto set = [&shader](const char* name, const auto& value, int type) {
    SetShaderValue(shader, GetShaderLocation(shader, name), &value, type);
  };
  const auto wide = static_cast<float>(frame.texture.width);
  const auto high = static_cast<float>(frame.texture.height);
  SetShaderValueTexture(shader, GetShaderLocation(shader, "depthMap"),
                        {.id = frame.depth.id,
                         .width = frame.texture.width,
                         .height = frame.texture.height,
                         .mipmaps = 1,
                         .format = PIXELFORMAT_UNCOMPRESSED_R32});
  set("finishPixel", Vector2{1.0f / wide, 1.0f / high}, SHADER_UNIFORM_VEC2);
  const auto near = static_cast<float>(rlGetCullDistanceNear());
  const auto far = static_cast<float>(rlGetCullDistanceFar());
  const float tall = std::tan(camera.fovy * DEG2RAD / 2.0f);
  set("finishView", Vector3{near, far, 2.0f * tall / high},
      SHADER_UNIFORM_VEC3);
  const Matrix seen = MatrixMultiply(
      GetCameraMatrix(camera),
      MatrixPerspective(camera.fovy * DEG2RAD, wide / high, near, far));
  SetShaderValueMatrix(shader, GetShaderLocation(shader, "finishBack"),
                       MatrixInvert(seen));
  const float scale = high / 1080.0f;
  set("finishLine",
      Vector4{kStyle.lines, std::max(line_width * scale, 1.0f),
              kStyle.line_dark, kStyle.fold},
      SHADER_UNIFORM_VEC4);
  constexpr float kFurther = 2.0f;
  set("finishReach", kStyle.line_reach * (1.0f + kFurther * aloft),
      SHADER_UNIFORM_FLOAT);
  set("finishFog", FogAloft({atmosphere.fog_near, atmosphere.fog_far}, aloft),
      SHADER_UNIFORM_VEC2);
  const std::array<float, 3> key = InkOf(atmosphere, Ink::kKey);
  set("finishInk",
      Vector4{key[0], key[1], key[2], kStyle.line_ink * atmosphere.inked},
      SHADER_UNIFORM_VEC4);
  set("finishPaper", kStyle.paper, SHADER_UNIFORM_FLOAT);
  set("finishSaturation", kStyle.saturation, SHADER_UNIFORM_FLOAT);
}

}  // namespace nanommo
