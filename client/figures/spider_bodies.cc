#include "client/figures/spider_bodies.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <vector>

namespace nanommo {

SpiderBodies::SpiderBodies()
    : meshes_{GenMeshSphere(1.0f, 8, 10), GenMeshCylinder(1.0f, 1.0f, 8),
              SkullFaces().Upload(), TaperFaces().Upload(),
              AbdomenFaces().Upload()} {}

SpiderBodies::~SpiderBodies() {
  for (const Mesh& mesh : meshes_) {
    UnloadMesh(mesh);
  }
}

const Mesh& SpiderBodies::MeshOf(const SpiderPart& part) const {
  return meshes_.at(static_cast<std::size_t>(part.shape));
}

void SpiderBodies::Add(const Figure& figure, std::span<const SpiderPart> parts,
                       Instances& into, Instances* cells) const {
  for (const SpiderPart& part : parts) {
    into.Add(MeshOf(part), part.transform,
             {.color = part.color,
              .emission = part.glow,
              .dissolve = figure.dissolve});
  }
  if (figure.corrupted && cells != nullptr) {
    AddCells(figure, parts, *cells);
  }
}

void SpiderBodies::AddCells(const Figure& figure,
                            std::span<const SpiderPart> parts,
                            Instances& into) const {
  std::vector<RigidPart> rigid;
  rigid.reserve(parts.size());
  for (const SpiderPart& part : parts) {
    rigid.push_back({.mesh = &MeshOf(part), .transform = part.transform});
  }
  constexpr uint32_t kVariants = 3;
  constexpr float kAcross = 2.0f;
  const uint32_t variant = figure.id % kVariants;
  std::unique_ptr<PartCells>& cells = cells_[{figure.kind, variant}];
  if (cells == nullptr) {
    cells = std::make_unique<PartCells>(rigid, figure.position,
                                        kAcross * figure.height, variant + 1);
  }
  cells->Add(rigid, CellLook(figure.id, figure.dissolve), into);
}

}  // namespace nanommo
