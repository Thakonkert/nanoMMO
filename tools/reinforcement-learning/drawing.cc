#include "tools/reinforcement-learning/drawing.h"

#include <array>
#include <cmath>

#include <mujoco/mujoco.h>
#include <raymath.h>

#include "client/render/glsl.h"

namespace nanommo {
namespace {

constexpr Color kDown = {64, 216, 90, 255};
constexpr Color kUp = {242, 64, 51, 255};

// From MuJoCo's row-major rotation matrix.
Matrix Rotation(const double* r) {
  const Vector3 cx = ToScreen(std::array<double, 3>{r[0], r[3], r[6]}.data());
  const Vector3 cy = ToScreen(std::array<double, 3>{r[1], r[4], r[7]}.data());
  const Vector3 cz = ToScreen(std::array<double, 3>{r[2], r[5], r[8]}.data());
  return {cx.x, cy.x, cz.x, 0, cx.y, cy.y, cz.y, 0,
          cx.z, cy.z, cz.z, 0, 0,    0,    0,    1};
}

Matrix Place(Matrix m, Vector3 p) {
  return MatrixMultiply(m, MatrixTranslate(p.x, p.y, p.z));
}

Color ColorOf(const float* rgba) {
  return {static_cast<unsigned char>(rgba[0] * 255),
          static_cast<unsigned char>(rgba[1] * 255),
          static_cast<unsigned char>(rgba[2] * 255), 255};
}

}  // namespace

Vector3 ToScreen(const double* p) {
  return {static_cast<float>(p[0]), static_cast<float>(p[2]),
          static_cast<float>(-p[1])};
}

Painter::Painter()
    : sphere_(GenMeshSphere(1, 16, 16)), cylinder_(GenMeshCylinder(1, 1, 16)) {
  material_ = LoadMaterialDefault();
  material_.shader = LoadGlslFiles("spider.vert", "spider.frag");
}

Painter::~Painter() {
  UnloadMesh(sphere_);
  UnloadMesh(cylinder_);
  UnloadShader(material_.shader);
}

void Painter::Ellipsoid(const double* p, const double* r, const double* size,
                        Color color) {
  Matrix m = Rotation(r);
  m = MatrixMultiply(MatrixScale(size[0], size[1], size[2]), m);
  Draw(sphere_, Place(m, ToScreen(p)), color);
}

void Painter::Capsule(Vector3 a, Vector3 b, float radius, Color color) {
  const Vector3 axis = Vector3Subtract(b, a);
  const float length = Vector3Length(axis);
  const Vector3 y = Vector3Scale(axis, 1 / length);
  const Vector3 side =
      std::abs(y.y) < 0.9f ? Vector3{0, 1, 0} : Vector3{1, 0, 0};
  const Vector3 x = Vector3Normalize(Vector3CrossProduct(side, y));
  const Vector3 z = Vector3CrossProduct(x, y);
  Matrix m = {x.x * radius,
              y.x * length,
              z.x * radius,
              a.x,
              x.y * radius,
              y.y * length,
              z.y * radius,
              a.y,
              x.z * radius,
              y.z * length,
              z.z * radius,
              a.z,
              0,
              0,
              0,
              1};
  Draw(cylinder_, m, color);
  Ball(a, radius, color);
  Ball(b, radius, color);
}

void Painter::Ball(Vector3 p, float radius, Color color) {
  Draw(sphere_,
       MatrixMultiply(MatrixScale(radius, radius, radius),
                      MatrixTranslate(p.x, p.y, p.z)),
       color);
}

void Painter::Draw(const Mesh& mesh, const Matrix& m, Color color) {
  material_.maps[MATERIAL_MAP_DIFFUSE].color = color;
  DrawMesh(mesh, material_, m);
}

void DrawSpider(Painter& painter, const SpiderBody& spider) {
  const mjModel& m = spider.model();
  const mjData& d = spider.data();
  for (int g = 0; g < m.ngeom; g++) {
    const double* p = d.geom_xpos + 3 * g;
    const double* r = d.geom_xmat + 9 * g;
    const double* size = m.geom_size + 3 * g;
    const Color color = ColorOf(m.geom_rgba + 4 * g);
    switch (m.geom_type[g]) {
      case mjGEOM_SPHERE:
        painter.Ball(ToScreen(p), static_cast<float>(size[0]), color);
        break;
      case mjGEOM_ELLIPSOID:
        painter.Ellipsoid(p, r, size, color);
        break;
      case mjGEOM_CAPSULE: {
        // A capsule's axis is its local z. size[1] is the half length.
        const std::array<double, 3> a = {p[0] - r[2] * size[1],
                                         p[1] - r[5] * size[1],
                                         p[2] - r[8] * size[1]};
        const std::array<double, 3> b = {p[0] + r[2] * size[1],
                                         p[1] + r[5] * size[1],
                                         p[2] + r[8] * size[1]};
        painter.Capsule(ToScreen(a.data()), ToScreen(b.data()),
                        static_cast<float>(size[0]), color);
        break;
      }
      default:  // the ground is drawn separately
        break;
    }
  }
  const auto feet = spider.Feet();
  const auto down = spider.FeetDown();
  for (int i = 0; i < 8; i++) {
    painter.Ball(ToScreen(feet[i].data()), 0.014f, down[i] ? kDown : kUp);
  }
}

SpiderCommand FromKeys() {
  SpiderCommand c;
  if (IsKeyDown(KEY_W)) c.forward += 0.4;
  if (IsKeyDown(KEY_S)) c.forward -= 0.15;
  if (IsKeyDown(KEY_A)) c.left += 0.25;
  if (IsKeyDown(KEY_D)) c.left -= 0.25;
  if (IsKeyDown(KEY_Q)) c.turn += 0.8;
  if (IsKeyDown(KEY_E)) c.turn -= 0.8;
  return c;
}

}  // namespace nanommo
