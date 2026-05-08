#pragma once

#include "hexchain/block.hpp"
#include "hexchain/lattice_store.hpp"
#include "hexchain/types.hpp"

#include <optional>

namespace hexchain {

/// Success is `std::nullopt`; otherwise the first validation failure.
[[nodiscard]] std::optional<ValidationError> validate_block(
    const HexBlock& block,
    const LatticeStore& store,
    const ConsensusParams& params);

[[nodiscard]] std::optional<ValidationError> validate_mml(
    const TensorMeta& tensor,
    const MmlParams& mml);

}  // namespace hexchain
