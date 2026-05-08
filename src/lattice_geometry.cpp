#include "hexchain/lattice_geometry.hpp"

namespace hexchain {

namespace {

[[nodiscard]] std::array<HCPCoord, 6> planar_offsets() noexcept {
    return {{
        {1, 0, 0},
        {1, -1, 0},
        {0, -1, 0},
        {-1, 0, 0},
        {-1, 1, 0},
        {0, 1, 0},
    }};
}

/// Upper three HCP links (toward increasing s); chosen so inverse pairs match lower layer.
[[nodiscard]] std::array<HCPCoord, 3> upper_offsets(bool a_layer) noexcept {
    if (a_layer) {
        return {{
            {0, 0, 1},
            {1, -1, 1},
            {-1, 0, 1},
        }};
    }
    return {{
        {0, 0, 1},
        {-1, 1, 1},
        {0, 1, 1},
    }};
}

[[nodiscard]] std::array<HCPCoord, 3> lower_offsets(bool a_layer) noexcept {
    if (a_layer) {
        return {{
            {0, 0, -1},
            {1, -1, -1},
            {-1, 0, -1},
        }};
    }
    return {{
        {0, 0, -1},
        {-1, 1, -1},
        {0, -1, -1},
    }};
}

}  // namespace

std::size_t HCPCoordHash::operator()(HCPCoord c) const noexcept {
    // SplitMix64-style mixing for deterministic cross-platform hashing.
    std::uint64_t x = (static_cast<std::uint64_t>(static_cast<std::uint32_t>(c.q)) << 32) ^
                      static_cast<std::uint32_t>(c.r);
    x ^= static_cast<std::uint64_t>(static_cast<std::uint32_t>(c.s)) << 16;
    x += 0x9E3779B97F4A7C15ULL;
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ULL;
    x = (x ^ (x >> 27)) * 0x94D049BB133111EBULL;
    return static_cast<std::size_t>(x ^ (x >> 31));
}

std::array<HCPCoord, 12> get_neighbors(HCPCoord c) noexcept {
    const bool a_layer = (c.s & 1) == 0;
    std::array<HCPCoord, 12> out{};
    std::size_t i = 0;
    for (const auto& d : planar_offsets()) {
        out[i++] = {c.q + d.q, c.r + d.r, c.s + d.s};
    }
    for (const auto& d : upper_offsets(a_layer)) {
        out[i++] = {c.q + d.q, c.r + d.r, c.s + d.s};
    }
    for (const auto& d : lower_offsets(a_layer)) {
        out[i++] = {c.q + d.q, c.r + d.r, c.s + d.s};
    }
    return out;
}

HCPCoord neighbor_slot_offset(std::size_t slot_index) noexcept {
    return get_neighbors({0, 0, 0})[slot_index];
}

}  // namespace hexchain
