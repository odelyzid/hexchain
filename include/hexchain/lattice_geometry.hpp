#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>

namespace hexchain {

/// Axial-style coordinates for basal hex grid plus stacking index `s` (ABAB HCP layers).
struct HCPCoord {
    std::int32_t q{};
    std::int32_t r{};
    std::int32_t s{};

    [[nodiscard]] bool operator==(const HCPCoord&) const noexcept = default;
};

struct HCPCoordHash {
    [[nodiscard]] std::size_t operator()(HCPCoord c) const noexcept;
};

/// Twelve nearest-neighbor offsets for HCP: 6 in-plane + 3 up + 3 down (parity-dependent).
[[nodiscard]] std::array<HCPCoord, 12> get_neighbors(HCPCoord c) noexcept;

/// Slot index `i` corresponds to `get_neighbors(center)[i]` for consistent MPP ordering.
[[nodiscard]] HCPCoord neighbor_slot_offset(std::size_t slot_index) noexcept;

}  // namespace hexchain
