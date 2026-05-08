#pragma once

#include "hexchain/lattice_geometry.hpp"
#include "hexchain/types.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace hexchain {

enum class SerializeError : std::uint8_t {
    None = 0,
    Overflow,
};

struct HexBlock {
    BlockHash parent_hash{};
    BlockHash tx_merkle_root{};
    std::uint64_t timestamp{0};
    std::uint64_t nonce{0};
    HCPCoord coord{};
    std::array<BlockHash, kNeighborSlots> neighbor_hashes{};
    TensorMeta tensor{};

    [[nodiscard]] BlockHash neighbor_merkle_root() const;

    /// PoW hash (single SHA-256) over canonical header fields including neighbor merkle root.
    [[nodiscard]] BlockHash pow_hash() const;

    [[nodiscard]] std::optional<SerializeError> serialize_pow_preimage(std::vector<std::byte>& out) const;
};

[[nodiscard]] bool append_i32_le(std::vector<std::byte>& out, std::int32_t v) noexcept;
[[nodiscard]] bool append_u64_le(std::vector<std::byte>& out, std::uint64_t v) noexcept;
[[nodiscard]] bool append_bytes(std::vector<std::byte>& out, std::span<const std::byte> chunk) noexcept;

[[nodiscard]] BlockHash sha256_span(std::span<const std::byte> data);
[[nodiscard]] BlockHash sha256_pair(const BlockHash& a, const BlockHash& b);

/// Bitcoin-style Merkle root over exactly `kNeighborSlots` leaf hashes (double-SHA256 pairs).
[[nodiscard]] BlockHash merkle_root_neighbors(std::span<const BlockHash, kNeighborSlots> leaves);

}  // namespace hexchain
