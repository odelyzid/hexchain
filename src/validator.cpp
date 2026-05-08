#include "hexchain/validator.hpp"

#include "hexchain/consensus.hpp"
#include "hexchain/lattice_geometry.hpp"
#include "hexchain/uint256.hpp"

#if defined(_MSC_VER)
#include <intrin.h>
#endif

namespace hexchain {

namespace {

[[nodiscard]] Uint256 block_hash_to_uint256(const BlockHash& h) noexcept {
    return Uint256(h);
}

[[nodiscard]] bool compression_ratio_within_limit(
    std::uint64_t num,
    std::uint64_t den,
    std::uint64_t max_num,
    std::uint64_t max_den) noexcept {
    if (den == 0 || max_den == 0) {
        return false;
    }
#if defined(_MSC_VER)
    std::uint64_t hi_l{};
    std::uint64_t hi_r{};
    const std::uint64_t lo_l = _umul128(num, max_den, &hi_l);
    const std::uint64_t lo_r = _umul128(max_num, den, &hi_r);
    if (hi_l != hi_r) {
        return hi_l < hi_r;
    }
    return lo_l <= lo_r;
#elif defined(__SIZEOF_INT128__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wpedantic"
    using u128 = unsigned __int128;
    const u128 lhs = static_cast<u128>(num) * static_cast<u128>(max_den);
    const u128 rhs = static_cast<u128>(max_num) * static_cast<u128>(den);
    const bool ok = lhs <= rhs;
#pragma GCC diagnostic pop
    return ok;
#else
#error "MML comparison requires MSVC _umul128 or GCC/Clang unsigned __int128"
#endif
}

}  // namespace

std::optional<ValidationError> validate_mml(const TensorMeta& tensor, const MmlParams& mml) {
    if (!compression_ratio_within_limit(
            tensor.compression_num,
            tensor.compression_den,
            mml.max_num,
            mml.max_den)) {
        return ValidationError::MmlExceeded;
    }
    return std::nullopt;
}

std::optional<ValidationError> validate_block(
    const HexBlock& block,
    const LatticeStore& store,
    const ConsensusParams& params) {
    const auto neighbors = get_neighbors(block.coord);
    for (std::size_t i = 0; i < kNeighborSlots; ++i) {
        const HCPCoord nb = neighbors[i];
        const BlockHash& claimed = block.neighbor_hashes[i];
        const auto at_lattice = store.hash_at(nb);
        if (is_empty_neighbor_slot(claimed)) {
            if (at_lattice.has_value()) {
                return ValidationError::LatticeMismatch;
            }
        } else {
            if (!at_lattice.has_value() || *at_lattice != claimed) {
                return ValidationError::LatticeMismatch;
            }
        }
    }

    const auto depth_of = [&store](const BlockHash& h) -> std::optional<std::uint64_t> {
        return store.depth_of(h);
    };

    const int k = count_mature_neighbors(block.neighbor_hashes, params.maturity_depth, depth_of);
    if (k == 0) {
        return ValidationError::NoMatureNeighbors;
    }

    const auto mml_err = validate_mml(block.tensor, params.mml);
    if (mml_err) {
        return mml_err;
    }

    const Uint256 base(params.base_target);
    const Uint256 target_eff =
        calculate_target(base, k, params.symmetry_num, params.symmetry_den);
    const BlockHash h = block.pow_hash();
    const Uint256 hv = block_hash_to_uint256(h);
    if (hv < target_eff) {
        return std::nullopt;
    }
    return ValidationError::PowTooHigh;
}

}  // namespace hexchain
