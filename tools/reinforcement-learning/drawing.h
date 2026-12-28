#ifndef NANOMMO_TOOLS_REINFORCEMENT_LEARNING_DRAWING_H_
#define NANOMMO_TOOLS_REINFORCEMENT_LEARNING_DRAWING_H_

#include <raylib.h>

#include "common/reinforcement-learning/body.h"
#include "common/reinforcement-learning/observation.h"

namespace nanommo {

/// MuJoCo is z-up, raylib y-up.
Vector3 ToScreen(const double* p);

/// Draws the geometry of a MuJoCo model with raylib. Needs a window.
class Painter {
 public:
  Painter();
  ~Painter();
  Painter(const Painter&) = delete;
  Painter& operator=(const Painter&) = delete;

  void Ellipsoid(const double* p, const double* r, const double* size,
                 Color color);
  void Capsule(Vector3 a, Vector3 b, float radius, Color color);
  void Ball(Vector3 p, float radius, Color color);

 private:
  void Draw(const Mesh& mesh, const Matrix& m, Color color);

  Mesh sphere_;
  Mesh cylinder_;
  Material material_;
};

/// Feet on the ground are green, the others red.
void DrawSpider(Painter& painter, const SpiderBody& spider);

/// W A S D to walk and Q E to turn, in m/s and rad/s.
SpiderCommand FromKeys();

}  // namespace nanommo

#endif  // NANOMMO_TOOLS_REINFORCEMENT_LEARNING_DRAWING_H_
