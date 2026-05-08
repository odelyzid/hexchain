#pragma once

#include "hexchain/lattice_geometry.hpp"
#include "hexchain/types.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <shared_mutex>
#include <unordered_map>

namespace hexchain {

struct BlockHashHash {
    [[nodiscard]] std::size_t operator()(const BlockHash& h) const noexcept {
        std::size_t x = 14695981039346656037ULL;
        for (std::byte b : h) {
            x ^= std::to_integer<std::size_t>(b);
            x *= 1099511628211ULL;
        }
        return x;
    }
};

/// Thread-safe voxel index: coordinate → block hash; hash → depth from genesis.
class LatticeStore {
public:
    [[nodiscard]] std::optional<BlockHash> hash_at(HCPCoord c) const;
    void insert(HCPCoord c, BlockHash hash, std::uint64_t depth);

    [[nodiscard]] std::optional<std::uint64_t> depth_of(const BlockHash& h) const;

private:
    mutable std::shared_mutex mtx_;
    std::unordered_map<HCPCoord, BlockHash, HCPCoordHash> coord_to_hash_;
    std::unordered_map<BlockHash, std::uint64_t, BlockHashHash> depth_;
};

}  // namespace hexchain
