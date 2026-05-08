#pragma once

#include <algorithm>
#include <array>
#include <climits>
#include <compare>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <optional>
#include <string>
#include <utility>

namespace hexchain {

/// Minimal big-endian uint256 for deterministic consensus math (no floating point).
class Uint256 {
public:
    static constexpr std::size_t kBytes = 32;

    Uint256() noexcept { std::memset(data_.data(), 0, data_.size()); }

    explicit Uint256(const std::array<std::byte, kBytes>& be) noexcept : data_(be) {}

    static std::optional<Uint256> from_uint64(std::uint64_t v) noexcept {
        Uint256 out{};
        for (std::size_t i = 0; i < sizeof(v); ++i) {
            out.data_[kBytes - 1 - i] = static_cast<std::byte>(
                static_cast<unsigned char>((v >> (8 * i)) & 0xFF));
        }
        return out;
    }

    [[nodiscard]] const std::array<std::byte, kBytes>& bytes() const noexcept { return data_; }

    [[nodiscard]] std::strong_ordering operator<=>(const Uint256& o) const noexcept {
        return std::lexicographical_compare_three_way(
            data_.begin(), data_.end(), o.data_.begin(), o.data_.end());
    }

    [[nodiscard]] bool operator==(const Uint256&) const noexcept = default;

    /// this = (this * mul) / div  with div > 0; overflow saturates to max value.
    void mul_div(std::uint32_t mul, std::uint32_t div) noexcept {
        if (div == 0) {
            return;
        }
        std::array<std::uint32_t, 8> a{};
        for (std::size_t i = 0; i < 8; ++i) {
            const std::size_t base = i * 4;
            a[i] = (static_cast<std::uint32_t>(std::to_integer<unsigned char>(data_[base])) << 24) |
                   (static_cast<std::uint32_t>(std::to_integer<unsigned char>(data_[base + 1])) << 16) |
                   (static_cast<std::uint32_t>(std::to_integer<unsigned char>(data_[base + 2])) << 8) |
                   static_cast<std::uint32_t>(std::to_integer<unsigned char>(data_[base + 3]));
        }
        std::uint64_t carry = 0;
        for (auto& limb : a) {
            const std::uint64_t v = static_cast<std::uint64_t>(limb) * mul + carry;
            limb = static_cast<std::uint32_t>(v & 0xFFFFFFFFu);
            carry = v >> 32U;
        }
        if (carry != 0) {
            *this = max_value();
            return;
        }
        std::uint64_t rem = 0;
        for (int i = static_cast<int>(a.size()) - 1; i >= 0; --i) {
            const std::uint64_t cur = (rem << 32U) | a[static_cast<std::size_t>(i)];
            a[static_cast<std::size_t>(i)] = static_cast<std::uint32_t>(cur / div);
            rem = cur % div;
        }
        for (std::size_t i = 0; i < 8; ++i) {
            const std::uint32_t v = a[i];
            const std::size_t base = i * 4;
            data_[base] = static_cast<std::byte>(static_cast<unsigned char>((v >> 24) & 0xFF));
            data_[base + 1] = static_cast<std::byte>(static_cast<unsigned char>((v >> 16) & 0xFF));
            data_[base + 2] = static_cast<std::byte>(static_cast<unsigned char>((v >> 8) & 0xFF));
            data_[base + 3] = static_cast<std::byte>(static_cast<unsigned char>(v & 0xFF));
        }
    }

    [[nodiscard]] static Uint256 max_value() noexcept {
        Uint256 m;
        m.data_.fill(static_cast<std::byte>(0xFF));
        return m;
    }

private:
    std::array<std::byte, kBytes> data_{};
};

}  // namespace hexchain
