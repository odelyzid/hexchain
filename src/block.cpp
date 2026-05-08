#include "hexchain/block.hpp"

#if defined(HEXCHAIN_USE_OPENSSL)
#include <openssl/evp.h>
#endif

#include <cstring>
#include <vector>

namespace hexchain {

namespace {

BlockHash sha256_once(std::span<const std::byte> data) {
#if defined(HEXCHAIN_USE_OPENSSL)
    BlockHash out{};
    unsigned int len = kHashBytes;
    EVP_MD_CTX* ctx = EVP_MD_CTX_new();
    if (!ctx) {
        return {};
    }
    if (EVP_DigestInit_ex(ctx, EVP_sha256(), nullptr) != 1 ||
        EVP_DigestUpdate(ctx, data.data(), data.size()) != 1 ||
        EVP_DigestFinal_ex(ctx, reinterpret_cast<unsigned char*>(out.data()), &len) != 1) {
        EVP_MD_CTX_free(ctx);
        return {};
    }
    EVP_MD_CTX_free(ctx);
    return out;
#else
    (void)data;
    return {};
#endif
}

BlockHash sha256_double_pair(const BlockHash& a, const BlockHash& b) {
    std::array<std::byte, kHashBytes * 2> buf{};
    std::memcpy(buf.data(), a.data(), kHashBytes);
    std::memcpy(buf.data() + kHashBytes, b.data(), kHashBytes);
    const BlockHash h1 = sha256_once(buf);
    return sha256_once(std::span<const std::byte>(h1.data(), h1.size()));
}

}  // namespace

bool append_i32_le(std::vector<std::byte>& out, std::int32_t v) noexcept {
    for (int i = 0; i < 4; ++i) {
        out.push_back(static_cast<std::byte>(static_cast<unsigned char>((static_cast<std::uint32_t>(v) >> (8 * i)) & 0xFF)));
    }
    return true;
}

bool append_u64_le(std::vector<std::byte>& out, std::uint64_t v) noexcept {
    for (int i = 0; i < 8; ++i) {
        out.push_back(static_cast<std::byte>(static_cast<unsigned char>((v >> (8 * i)) & 0xFF)));
    }
    return true;
}

bool append_bytes(std::vector<std::byte>& out, std::span<const std::byte> chunk) noexcept {
    out.insert(out.end(), chunk.begin(), chunk.end());
    return true;
}

BlockHash sha256_span(std::span<const std::byte> data) { return sha256_once(data); }

BlockHash sha256_pair(const BlockHash& a, const BlockHash& b) {
    std::array<std::byte, kHashBytes * 2> buf{};
    std::memcpy(buf.data(), a.data(), kHashBytes);
    std::memcpy(buf.data() + kHashBytes, b.data(), kHashBytes);
    return sha256_once(buf);
}

BlockHash merkle_root_neighbors(std::span<const BlockHash, kNeighborSlots> leaves) {
    std::vector<BlockHash> level(leaves.begin(), leaves.end());
    while (level.size() > 1) {
        std::vector<BlockHash> next;
        for (std::size_t i = 0; i < level.size(); i += 2) {
            if (i + 1 < level.size()) {
                next.push_back(sha256_double_pair(level[i], level[i + 1]));
            } else {
                next.push_back(sha256_double_pair(level[i], level[i]));
            }
        }
        level = std::move(next);
    }
    return level.front();
}

BlockHash HexBlock::neighbor_merkle_root() const {
    return merkle_root_neighbors(std::span<const BlockHash, kNeighborSlots>(neighbor_hashes));
}

std::optional<SerializeError> HexBlock::serialize_pow_preimage(std::vector<std::byte>& out) const {
    out.clear();
    if (!append_bytes(out, std::span<const std::byte>(parent_hash.data(), parent_hash.size()))) {
        return SerializeError::Overflow;
    }
    if (!append_bytes(out, std::span<const std::byte>(tx_merkle_root.data(), tx_merkle_root.size()))) {
        return SerializeError::Overflow;
    }
    if (!append_u64_le(out, timestamp)) {
        return SerializeError::Overflow;
    }
    if (!append_u64_le(out, nonce)) {
        return SerializeError::Overflow;
    }
    if (!append_i32_le(out, coord.q) || !append_i32_le(out, coord.r) || !append_i32_le(out, coord.s)) {
        return SerializeError::Overflow;
    }
    const BlockHash nm = neighbor_merkle_root();
    if (!append_bytes(out, std::span<const std::byte>(nm.data(), nm.size()))) {
        return SerializeError::Overflow;
    }
    if (!append_u64_le(out, tensor.expected_capacity)) {
        return SerializeError::Overflow;
    }
    if (!append_u64_le(out, tensor.actual_capacity)) {
        return SerializeError::Overflow;
    }
    if (!append_u64_le(out, tensor.compression_num)) {
        return SerializeError::Overflow;
    }
    if (!append_u64_le(out, tensor.compression_den)) {
        return SerializeError::Overflow;
    }
    return std::nullopt;
}

BlockHash HexBlock::pow_hash() const {
    std::vector<std::byte> buf;
    const auto err = serialize_pow_preimage(buf);
    if (err) {
        return {};
    }
    return sha256_once(std::span<const std::byte>(buf.data(), buf.size()));
}

}  // namespace hexchain
