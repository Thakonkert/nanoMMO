#include "client/figures/relief.h"

#include <algorithm>
#include <array>
#include <cstddef>

#include <raymath.h>

namespace nanommo {

namespace {

bool Flat(const std::array<Vector3, 3>& face) {
  return Vector3LengthSqr(
             Vector3CrossProduct(Vector3Subtract(face[1], face[0]),
                                 Vector3Subtract(face[2], face[0]))) < 1e-9f;
}

}  // namespace

void AddRelief(Pieces& pieces, std::span<const Station> stations,
               std::span<const Edge> section, const Finish& finish) {
  const auto corner = [](const Station& station, const Edge& edge) {
    Vector3 at = Vector3Add(
        station.at, Vector3Scale(station.side, edge.across * station.wide));
    at.y += edge.up * station.tall;
    return at;
  };
  for (std::size_t s = 0; s + 1 < stations.size(); ++s) {
    for (std::size_t e = 0; e + 1 < section.size(); ++e) {
      const Vector3 a = corner(stations[s], section[e]);
      const Vector3 b = corner(stations[s + 1], section[e]);
      const Vector3 c = corner(stations[s], section[e + 1]);
      const Vector3 d = corner(stations[s + 1], section[e + 1]);
      Finish how = finish;
      how.glow = std::max(finish.glow, section[e].glow);
      for (const std::array<Vector3, 3>& face :
           {std::array{a, b, c}, std::array{c, b, d}}) {
        if (!Flat(face)) {
          pieces.Add(face[0], face[1], face[2], section[e].color, how);
        }
      }
    }
  }
}

void AddGroove(Pieces& pieces, std::span<const Station> stations,
               const Groove& groove, float left) {
  const Color dark = ColorLerp(groove.lip, BLACK, 0.6f);
  const Finish finish = {.left = left};
  const std::array<Edge, 3> one = {Edge{2.5f, -0.5f, groove.lip},
                                   {1.35f, 1.0f, dark, 0.35f * groove.glow},
                                   {0.8f, 0.1f}};
  std::array<Edge, 3> other = one;
  for (Edge& edge : other) {
    edge.across = -edge.across;
  }
  AddRelief(pieces, stations, one, finish);
  AddRelief(pieces, stations, other, finish);
  if (groove.filled) {
    const std::array<Edge, 2> bed = {
        Edge{0.84f, 0.12f, groove.bed, groove.glow}, {-0.84f, 0.12f}};
    AddRelief(pieces, stations, bed, finish);
  }
}

}  // namespace nanommo
