#pragma once

#include "hexchain/types.hpp"
#include "hexchain/uint256.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <functional>
#include <optional>

namespace hexchain {

/// Target_eff = T_base * (symmetry_num/symmetry_den)^k is equivalent to dividing by an isolation
/// penalty I(k) ∝ (symmetry_den/symmetry_num)^k in rational arithmetic (per-step rounding matches this loop).
[[nodiscard]] inline Uint256 calculate_target(
    const Uint256& base_target,
    int mature_neighbors,
    std::uint64_t symmetry_num,
    std::uint64_t symmetry_den) noexcept {
    int k = std::clamp(mature_neighbors, 0, 12);
    Uint256 t = base_target;
    const auto sn = static_cast<std::uint32_t>(symmetry_num);
    const auto sd = static_cast<std::uint32_t>(symmetry_den == 0 ? 1u : symmetry_den);
    for (int i = 0; i < k; ++i) {
        t.mul_div(sn, sd);
    }
    return t;
}

/// Isolation narrative: Target_eff ≈ T_base / I(k) with I decreasing as k grows (easier when denser).
/// Integer realization matches `calculate_target` with the same step rounding (document-only helper).
[[nodiscard]] inline Uint256 calculate_target_from_isolation_story(
    const Uint256& base_target,
    int mature_neighbors,
    const ConsensusParams& p) noexcept {
    return calculate_target(base_target, mature_neighbors, p.symmetry_num, p.symmetry_den);
}

/// Count neighbors that are non-empty, resolve to a depth > maturity_depth.
[[nodiscard]] inline int count_mature_neighbors(
    const std::array<BlockHash, kNeighborSlots>& neighbor_hashes,
    std::uint64_t maturity_depth,
    const std::function<std::optional<std::uint64_t>(const BlockHash&)>& depth_of) noexcept {
    int k = 0;
    for (const auto& h : neighbor_hashes) {
        if (is_empty_neighbor_slot(h)) {
            continue;
        }
        const auto d = depth_of(h);
        if (d && *d > maturity_depth) {
            ++k;
        }
    }
    return k;
}

/// Densest-manifold / fork-choice stub: local PoW score placeholder (extend with causal cone later).
[[nodiscard]] inline std::uint64_t subgraph_weight_stub_local_pow(
    std::uint64_t hash_below_target_bits) noexcept {
    return hash_below_target_bits;
}

}  // namespace hexchain
