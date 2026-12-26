#include "client/figures/lazy_characters.h"

#include <utility>

namespace nanommo {

void LazyCharacters::Add(uint32_t id, Build build) {
  looks_.insert_or_assign(id, Looks{.build = std::move(build)});
}

const Characters* LazyCharacters::Find(uint32_t id) const {
  const auto found = looks_.find(id);
  if (found == looks_.end()) {
    return nullptr;
  }
  Looks& looks = found->second;
  if (looks.build) {
    looks.built = std::exchange(looks.build, nullptr)();
  }
  return looks.built.get();
}

}  // namespace nanommo
