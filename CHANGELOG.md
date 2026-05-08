# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [0.1.0] - 2026-05-08

### Added

- HCP lattice geometry (`HCPCoord`, 12-neighbor offsets, coordinate hash).
- Consensus helpers: fixed-point `calculate_target`, mature-neighbor counting.
- `HexBlock` header serialization, SHA-256 PoW hash, neighbor Merkle root (OpenSSL).
- Thread-safe `LatticeStore` and block validation (MPP alignment, maturity, MML rational check, PoW vs target).
- Demo binary `hexchain_node`: genesis rejection + six rim blocks (“crystalline cluster”).
- CMake build, MIT license, CI workflow (Ubuntu).
