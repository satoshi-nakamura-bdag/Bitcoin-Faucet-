# BTCN Testnet Identity V1

Status: identity specification and deterministic genesis test implemented. This does not mean a public Testnet is deployed or that peer discovery/synchronization is active.

## Network identity

| Parameter | Testnet V1 value |
|---|---|
| Network name | Bitcoin Network Testnet |
| Namespace | BTCN |
| Network magic (hex) | `42544354` (ASCII `BTCT`) |
| P2P port | `19444` |
| P2P protocol | `2` |
| Genesis timestamp | `1797292800` (2026-12-15 00:00:00 UTC) |
| Genesis header version | `1` |
| Genesis height | `0` |
| Genesis previous hash | 32 zero bytes |
| Genesis transaction Merkle root | 32 zero bytes |
| Genesis legacy commitment field | 32 zero bytes |

## Deterministic identifiers

The genesis header uses the canonical 116-byte V1 serialization defined by `btcF_block_header_serialize`. Its double-SHA256 hash is:

`b56ba9ee09f2f05318b822d75ac4650ac6e11bfbf583242bccc4e6a0accbcebb`

The 32-byte chain ID is SHA-256 of the exact byte concatenation:

`BTCN-TESTNET-CHAIN-ID-V1` || genesis_hash

Result:

`50ab5b32f3d1cdb39f02cb88dd2514f532e0803ef4a524ca22f1df37ea2a4ea9`

The implementation constants and deterministic test are in `include/btcn_testnet_v1.h` and `tests/test_btcn_testnet_v1.c`.

## Compatibility and safety

- These values identify the development Testnet only; they are not Mainnet parameters.
- Do not silently change the magic, chain ID, genesis header, genesis hash, port, or protocol version after distributing Testnet V1 software.
- A reset that changes the genesis header/hash must use a separately versioned Testnet identity.
- The zero genesis commitment is an empty genesis-header commitment only; it does not activate PoNP, BFT, block production, or rewards.
- No public seed peers or DNS seed names are defined by this identity milestone. Do not invent endpoints or report automatic Internet peer discovery as operational.
- The node transport remains a handshake bootstrap. Header/block synchronization, transaction relay, persistent chainstate integration, complete BFT, and authenticated PoNP accounting remain separate work.
- Wallet and Miner must use these constants internally rather than asking end users to enter network magic, chain ID, or genesis hash. Automatic peer discovery still requires a separately implemented and operated discovery path.

## Local development node

After the node executable is updated to consume the built-in Testnet identity, its intended P2P listen port is `19444`. Until that integration and multi-node tests are complete, configure no public node as a trusted seed and do not use real funds.
