#include "hexchain/lattice_store.hpp"

#include <mutex>
#include <shared_mutex>

namespace hexchain {

std::optional<BlockHash> LatticeStore::hash_at(HCPCoord c) const {
    std::shared_lock lk(mtx_);
    const auto it = coord_to_hash_.find(c);
    if (it == coord_to_hash_.end()) {
        return std::nullopt;
    }
    return it->second;
}

void LatticeStore::insert(HCPCoord c, BlockHash hash, std::uint64_t depth) {
    std::unique_lock lk(mtx_);
    coord_to_hash_[c] = hash;
    depth_[hash] = depth;
}

std::optional<std::uint64_t> LatticeStore::depth_of(const BlockHash& h) const {
    std::shared_lock lk(mtx_);
    const auto it = depth_.find(h);
    if (it == depth_.end()) {
        return std::nullopt;
    }
    return it->second;
}

}  // namespace hexchain
