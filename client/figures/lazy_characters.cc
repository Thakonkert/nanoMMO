#include "client/figures/lazy_characters.h"

#include <algorithm>
#include <cstdint>
#include <set>
#include <utility>

namespace nanommo {

void LazyCharacters::Add(uint32_t id, Build build) {
  looks_.insert_or_assign(id, Looks{.build = std::move(build)});
}

bool LazyCharacters::BuildNext(const std::set<uint32_t>& ids) const {
  const auto next = std::ranges::find_if(ids, [this](uint32_t id) {
    const auto found = looks_.find(id);
    return found != looks_.end() && found->second.build;
  });
  if (next == ids.end()) {
    return false;
  }
  Find(*next);
  return true;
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
