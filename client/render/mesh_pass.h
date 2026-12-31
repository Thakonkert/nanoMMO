#ifndef NANOMMO_CLIENT_RENDER_MESH_PASS_H_
#define NANOMMO_CLIENT_RENDER_MESH_PASS_H_

#include <raylib.h>

namespace nanommo {

/// Draws meshes one at a time with world.vert and world.frag, shaded as held
/// items are. The shader is bound for the life of the object, inside
/// BeginMode3D or a shadow map's Begin().
class MeshPass {
 public:
  /// The shader, with the locations that a pass sets.
  struct Program {
    explicit Program(Shader shader);

    Shader shader;
    int emission;
    int rimmed;
  };

  struct Work {
    int draws = 0;
    int triangles = 0;
  };

  explicit MeshPass(const Program& program);
  ~MeshPass();

  MeshPass(const MeshPass&) = delete;
  MeshPass& operator=(const MeshPass&) = delete;

  /// Of the meshes after it.
  void Place(const Matrix& at) const;
  void Light(float emission) const;

  void Draw(const Mesh& mesh);

  const Work& work() const { return work_; }

 private:
  const Program& program_;
  unsigned int bound_ = 0;
  Work work_;
};

}  // namespace nanommo

#endif  // NANOMMO_CLIENT_RENDER_MESH_PASS_H_
