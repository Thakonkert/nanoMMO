#include "client/render/mesh_pass.h"

#include <array>

#include <raylib.h>
#include <raymath.h>
#include <rlgl.h>

namespace nanommo {

MeshPass::Program::Program(Shader shader)
    : shader(shader),
      emission(GetShaderLocation(shader, "emission")),
      rimmed(GetShaderLocation(shader, "rimmed")) {}

MeshPass::MeshPass(const Program& program) : program_(program) {
  constexpr std::array<float, 4> kWhite = {1.0f, 1.0f, 1.0f, 1.0f};
  constexpr std::array<float, 4> kNone{};
  rlDrawRenderBatchActive();
  rlEnableShader(program_.shader.id);
  rlSetUniform(program_.shader.locs[SHADER_LOC_COLOR_DIFFUSE], kWhite.data(),
               SHADER_UNIFORM_VEC4, 1);
  rlSetVertexAttributeDefault(RL_DEFAULT_SHADER_ATTRIB_LOCATION_TANGENT,
                              kNone.data(), RL_SHADER_ATTRIB_VEC4, 4);
  rlActiveTextureSlot(0);
  rlEnableTexture(rlGetTextureIdDefault());
  // Shaded as a held item is, which keeps more of its color in a print.
  constexpr float kFigure = 1.0f;
  rlSetUniform(program_.rimmed, &kFigure, SHADER_UNIFORM_FLOAT, 1);
}

MeshPass::~MeshPass() {
  constexpr float kLand = 0.0f;
  rlSetUniform(program_.rimmed, &kLand, SHADER_UNIFORM_FLOAT, 1);
  rlDisableVertexArray();
  rlDisableTexture();
  rlDisableShader();
}

void MeshPass::Place(const Matrix& at) const {
  const Shader& shader = program_.shader;
  const Matrix view =
      MatrixMultiply(rlGetMatrixTransform(), rlGetMatrixModelview());
  rlSetUniformMatrix(
      shader.locs[SHADER_LOC_MATRIX_MVP],
      MatrixMultiply(MatrixMultiply(at, view), rlGetMatrixProjection()));
  rlSetUniformMatrix(shader.locs[SHADER_LOC_MATRIX_MODEL], at);
  rlSetUniformMatrix(shader.locs[SHADER_LOC_MATRIX_NORMAL],
                     MatrixTranspose(MatrixInvert(at)));
}

void MeshPass::Light(float emission) const {
  rlSetUniform(program_.emission, &emission, SHADER_UNIFORM_FLOAT, 1);
}

void MeshPass::Draw(const Mesh& mesh) {
  if (bound_ != mesh.vaoId) {
    rlEnableVertexArray(mesh.vaoId);
    bound_ = mesh.vaoId;
  }
  rlDrawVertexArray(0, mesh.vertexCount);
  ++work_.draws;
  work_.triangles += mesh.triangleCount;
}

}  // namespace nanommo
