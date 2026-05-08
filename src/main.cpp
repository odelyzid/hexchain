#include "hexchain/block.hpp"
#include "hexchain/consensus.hpp"
#include "hexchain/lattice_geometry.hpp"
#include "hexchain/lattice_store.hpp"
#include "hexchain/types.hpp"
#include "hexchain/uint256.hpp"
#include "hexchain/validator.hpp"

#include <cstddef>
#include <cstdint>
#include <iostream>
#include <optional>

namespace {

using namespace hexchain;

[[nodiscard]] Uint256 max_target() noexcept {
    return Uint256::max_value();
}

void fill_neighbor_slots_from_store(HexBlock& block, const LatticeStore& store) noexcept {
    const auto nb = get_neighbors(block.coord);
    for (std::size_t i = 0; i < kNeighborSlots; ++i) {
        const auto h = store.hash_at(nb[i]);
        if (h) {
            block.neighbor_hashes[i] = *h;
        } else {
            block.neighbor_hashes[i] = kNeighborSlotEmpty;
        }
    }
}

[[nodiscard]] HexBlock mine_pow(HexBlock block, const Uint256& target_eff) {
    for (std::uint64_t n = 0;; ++n) {
        block.nonce = n;
        const Uint256 hv(block.pow_hash());
        if (hv < target_eff) {
            return block;
        }
    }
}

[[nodiscard]] std::uint64_t expected_capacity_proxy(std::uint64_t occupied_neighbors) noexcept {
    return 1000ULL + occupied_neighbors * 250ULL;
}

[[nodiscard]] std::uint64_t count_nonempty_neighbors(const HexBlock& b) noexcept {
    std::uint64_t n = 0;
    for (const auto& h : b.neighbor_hashes) {
        if (!is_empty_neighbor_slot(h)) {
            ++n;
        }
    }
    return n;
}

}  // namespace

int main() {
    using namespace hexchain;

    ConsensusParams params{};
    params.maturity_depth = 10;
    params.symmetry_num = 115;
    params.symmetry_den = 100;
    params.base_target = max_target().bytes();
    params.mml.max_num = 100;
    params.mml.max_den = 100;

    LatticeStore store;

    const Uint256 t_base(params.base_target);

    std::cout << "Hexchain 2.0 — crystalline cluster demo\n";

    HexBlock genesis{};
    genesis.coord = {0, 0, 0};
    genesis.timestamp = 1;
    genesis.tensor.expected_capacity = expected_capacity_proxy(0);
    genesis.tensor.actual_capacity = genesis.tensor.expected_capacity;
    genesis.tensor.compression_num = 1;
    genesis.tensor.compression_den = 1;

    genesis = mine_pow(genesis, max_target());
    const BlockHash genesis_hash = genesis.pow_hash();

    std::cout << "Genesis center mined at (0,0,0); validating expects failure (k==0): ";
    if (const auto e = validate_block(genesis, store, params)) {
        std::cout << "reject as intended (" << to_string(*e) << ")\n";
    } else {
        std::cout << "unexpected success\n";
        return 1;
    }

    store.insert(genesis.coord, genesis_hash, 11);

    const HCPCoord origin{0, 0, 0};
    const auto basal = get_neighbors(origin);
    std::cout << "Mining 6 basal neighbors around origin (single-layer hex ring):\n";

    for (int i = 0; i < 6; ++i) {
        const HCPCoord rim = basal[static_cast<std::size_t>(i)];
        HexBlock b{};
        b.coord = rim;
        b.timestamp = 2 + static_cast<std::uint64_t>(i);

        fill_neighbor_slots_from_store(b, store);

        const std::uint64_t occupied = count_nonempty_neighbors(b);
        b.tensor.expected_capacity = expected_capacity_proxy(occupied);
        b.tensor.actual_capacity = b.tensor.expected_capacity;
        b.tensor.compression_num = 95;
        b.tensor.compression_den = 100;

        const int k = count_mature_neighbors(
            b.neighbor_hashes,
            params.maturity_depth,
            [&store](const BlockHash& h) { return store.depth_of(h); });

        const Uint256 target_eff =
            calculate_target(t_base, k, params.symmetry_num, params.symmetry_den);

        std::cout << "  rim (" << rim.q << "," << rim.r << "," << rim.s << ") occupied_slots=" << occupied
                  << " k_mature=" << k << " symmetry_steps=" << k << "\n";

        b = mine_pow(b, target_eff);
        const BlockHash bh = b.pow_hash();

        if (const auto err = validate_block(b, store, params)) {
            std::cerr << "validation failed: " << to_string(*err) << "\n";
            return 3;
        }
        store.insert(rim, bh, 12 + static_cast<std::uint64_t>(i));
        std::cout << "    PoW OK vs Target_eff; stored depth=" << (12 + i) << "\n";
    }

    std::cout << "Crystalline ring complete (7 blocks including genesis).\n";
    std::cout << "Fork-choice stub local PoW score placeholder: " << subgraph_weight_stub_local_pow(64)
              << "\n";
    return 0;
}
