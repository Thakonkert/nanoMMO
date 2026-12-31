#ifndef NANOMMO_CLIENT_FIGURES_SPIDER_BODIES_H_
#define NANOMMO_CLIENT_FIGURES_SPIDER_BODIES_H_

#include <array>
#include <cstdint>
#include <map>
#include <memory>
#include <span>
#include <utility>

#include <raylib.h>

#include "client/figures/animator.h"
#include "client/figures/corruption.h"
#include "client/figures/spiders.h"
#include "client/render/instances.h"

namespace nanommo {

/// The meshes of the parts that Spiders places, and the corruption on them.
class SpiderBodies {
 public:
  /// Needs a window.
  SpiderBodies();
  ~SpiderBodies();

  SpiderBodies(const SpiderBodies&) = delete;
  SpiderBodies& operator=(const SpiderBodies&) = delete;

  /// `cells` takes the cells of a corrupted one, and may be null.
  void Add(const Figure& figure, std::span<const SpiderPart> parts,
           Instances& into, Instances* cells) const;

 private:
  const Mesh& MeshOf(const SpiderPart& part) const;
  void AddCells(const Figure& figure, std::span<const SpiderPart> parts,
                Instances& into) const;

  /// By SpiderPart::Shape.
  std::array<Mesh, 5> meshes_;
  /// By kind and variant, built when first drawn.
  mutable std::map<std::pair<uint32_t, uint32_t>, std::unique_ptr<PartCells>>
      cells_;
};

}  // namespace nanommo

#endif  // NANOMMO_CLIENT_FIGURES_SPIDER_BODIES_H_
