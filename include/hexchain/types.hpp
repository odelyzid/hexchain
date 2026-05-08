#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace hexchain {

inline constexpr std::size_t kHashBytes = 32;
inline constexpr std::size_t kNeighborSlots = 12;

/// Sentinel for unoccupied neighbor slot in MPP (Multi-Parent Proof).
inline constexpr std::array<std::byte, kHashBytes> kNeighborSlotEmpty{};

using BlockHash = std::array<std::byte, kHashBytes>;

inline bool is_empty_neighbor_slot(const BlockHash& h) noexcept {
    return h == kNeighborSlotEmpty;
}

enum class ValidationError : std::uint32_t {
    Ok = 0,
    StructuralInvalid,
    LatticeMismatch,
    NoMatureNeighbors,
    PowTooHigh,
    MmlExceeded,
    MissingPrevBlock,
};

inline std::string_view to_string(ValidationError e) noexcept {
    switch (e) {
        case ValidationError::Ok:
            return "Ok";
        case ValidationError::StructuralInvalid:
            return "StructuralInvalid";
        case ValidationError::LatticeMismatch:
            return "LatticeMismatch";
        case ValidationError::NoMatureNeighbors:
            return "NoMatureNeighbors";
        case ValidationError::PowTooHigh:
            return "PowTooHigh";
        case ValidationError::MmlExceeded:
            return "MmlExceeded";
        case ValidationError::MissingPrevBlock:
            return "MissingPrevBlock";
    }
    return "Unknown";
}

/// MML: maximum allowed compression ratio as rational actual_num/actual_den <= max_num/max_den.
struct MmlParams {
    std::uint64_t max_num{95};
    std::uint64_t max_den{100};
};

/// Tensor/compute proxy: expected capacity scales with local coordination; actual from header.
struct TensorMeta {
    std::uint64_t expected_capacity{0};
    std::uint64_t actual_capacity{0};
    std::uint64_t compression_num{1};
    std::uint64_t compression_den{1};
};

struct ConsensusParams {
    std::uint64_t maturity_depth{10};
    std::uint64_t symmetry_num{115};
    std::uint64_t symmetry_den{100};
    /// Baseline target for k=0 mature neighbors (hardest).
    std::array<std::byte, kHashBytes> base_target{};
    MmlParams mml{};
};

}  // namespace hexchain
