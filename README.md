# Bitcoin Network (BTC)

An independent Bitcoin-inspired network relaunch concept: a new Layer 1 with a 21 million BTC maximum supply and a mobile-accessible participation model, inspired by the open, peer-to-peer launch philosophy of 2009. This is a new project, not the original Bitcoin network, Bitcoin Core, or an official continuation of them.

Bitcoin Network is an independent blockchain project exploring **Proof of Network Participation (PoNP)**: a verifiable, eligibility-based reward distribution model intended to make network participation accessible through mobile devices.

> Bitcoin Network is an independent project. It is not Bitcoin (BTC), is not affiliated with Bitcoin Core or Bitcoin Knots, and does not claim endorsement by their developers.

## Project documentation

- [Official project overview](docs/PROJECT_OVERVIEW.md)
- [Whitepaper draft 0.1](docs/WHITEPAPER.md)
- [Monetary design](docs/ECONOMICS.md)
- [Proof of Network Participation engineering status](docs/CONSENSUS_STATUS.md)
- [V-SHA256 virtual participation engine specification](docs/V-SHA256_V1.md)
- [Transaction encoding and parser](docs/TRANSACTION_ENCODING_V1.md)
- [Virtual participation accounting units (legacy VFH/VFD engineering names)](docs/VIRTUAL_POF_UNITS_V1.md)
- [PoNP participation registry and recovery snapshot](docs/POF_PARTICIPATION_REGISTRY_V1.md)
- [Paid participation devices](docs/PAID_DEVICES.md)
- [Post-quantum security roadmap](docs/POST_QUANTUM_ROADMAP.md)
- [Future mobile participation application specification](docs/FAUCET_APP_SPEC.md)
- [AI Marketplace specification](docs/AI_MARKETPLACE_SPEC.md)
- [Wallet WIF and key-management specification](docs/WALLET_PRIVATE_KEY_FORMAT_V1.md)
- [UTXO ledger engineering status](docs/UTXO_LEDGER_V1.md)
- [BTCN node transport bootstrap](docs/BTCN_NODE_TRANSPORT_BOOTSTRAP_V1.md)
- [BTCN native always-on core hosting](deploy/native/README.md)
- [BTCN full-block envelope V1](docs/BTCN_BLOCK_ENVELOPE_V1.md)
- [BTCN BFT commit gate](docs/BTCN_BFT_COMMIT_GATE_V1.md)
- [P2P frame protocol](docs/P2P_FRAME_V1.md)
- [P2P connected peer registry](docs/P2P_PEER_REGISTRY_V1.md)
- [Proprietary licensing and official-app security policy](docs/PROPRIETARY_LICENSE_AND_OFFICIAL_APP_SECURITY.md)

## Project goals

- Build an independent blockchain with BTC as its native asset.
- Power a decentralized AI Marketplace where BTC is used to purchase AI models, agents, inference, compute, applications, training, and data services.
- Support verifiable off-chain AI service delivery with on-chain commitments, payment, and settlement.
- Design PoNP block production and reward validation without conventional CPU/GPU proof-of-work mining.
- Provide a mobile application for participation, device eligibility, and reward tracking. The application is a client, not an authority that can mint coins.
- Enforce a hard maximum supply of **21,000,000 BTC** through deterministic consensus rules.
- Design for post-quantum cryptographic agility, including a carefully reviewed hybrid transition.
- Make issuance, allocation, validation, and anti-abuse rules transparent and testable.

## Initial economic parameters

| Parameter | Initial specification |
| --- | ---: |
| Maximum supply | 21,000,000 BTC |
| Developer allocation | 1,100,000 BTC |
| Early-market reserve | 1,000,000 BTC |
| Network participation distribution budget | 18,900,000 BTC |
| Target block interval | 5 minutes |
| Average target blocks per day | 288 |
| Initial reward reference | 50 BTC |
| Planned halving interval | 4 months |

The allocations are included within the 21 million cap. The 50 BTC figure is a design reference, **not** a rule allowing every device to receive 50 BTC per block. The five-minute interval implies a target average of 288 blocks per 24-hour day; actual production can vary. Claim eligibility, reward calculation, epoch boundaries, rounding, and the complete emission schedule must be specified and enforced by consensus before a network launch.

## Repository status

This repository remains an early engineering project, not a production blockchain or Mainnet release. The C scaffold currently includes supply and amount invariants, block-header and Merkle primitives, transaction serialization and identifiers, block-header linkage and ordered transaction-Merkle commitment checks, a bounded full-block V1 envelope codec that verifies canonical transactions and the ordered transaction Merkle root, an in-memory UTXO ledger with callback-gated atomic transaction application, experimental all-or-nothing ordinary-transaction block application, and checksummed snapshot persistence, a bounded checksummed P2P frame codec with blocking POSIX stream send/receive helpers, a version/chain/genesis handshake over connected sockets, nonce-bound ping/pong keepalive, canonical `inv`/`getdata`/`notfound` inventory message transport, bounded peer-scoped outstanding-request tracking and a bounded connected-peer registry, Ed25519 prototype primitives, and secp256k1 wallet primitives for WIF encoding/decoding, compressed public keys, DER low-S digest signatures, Base58Check address encoding, and an scrypt/AES-256-GCM keystore container with atomic encrypted-file save/load helpers. A small wallet-manager API now creates encrypted wallet files, imports WIF, derives addresses, supports atomic keystore passphrase rotation, and exports WIF only on explicit request using caller-supplied network prefixes. The PoNP participation registry now supports replay-protected event admission and deterministic checksummed snapshot save/load. These are tested primitives, not a complete node or audited wallet: BTC network prefixes, transaction sighash and script rules, wallet UI, Android hardware-backed secure-storage integration, backup/restore UX, and authenticated consensus recovery remain unfinished. An experimental `btcn_node` transport executable now supports configured inbound/outbound TCP peer sessions, BTCN version/genesis identity handshake, `verack`, and ping/pong; a two-node loopback integration test verifies peer handshakes, bounded header synchronization, and outbound reconnection. An experimental BFT commit gate now advances an in-memory block-header tip only after a matching >2/3 PRECOMMIT certificate from an explicitly configured validator set. These milestones are not a complete node or production consensus. Full block/transaction object serving and synchronization (the block codec and atomic UTXO block-application primitives are not yet integrated into the node), peer discovery and authenticated peer identity, durable chainstate and checkpoint recovery, mempool and complete consensus-level block validation, BFT round orchestration and validator-set governance, normative PoNP/VFH/VFD/VShare proof and reward rules, wallet/miner RPC integration, Testnet adversarial testing, and independent security review remain to be implemented.

## Brand identity

The selected BTC visual reference is Satoshi Nakamoto's historic gold Bitcoin coin emblem. See [BRAND_IDENTITY.md](docs/BRAND_IDENTITY.md).

## Build and test

Requirements: CMake 3.20+ and a C11 compiler.

```sh
cmake -S . -B build
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

## Security

Post-quantum security is a design objective, not a claim that this repository or any released network is already quantum-resistant. Cryptographic algorithms and implementations must be selected, integrated, tested, and independently reviewed before production use.

Do not use this software to hold funds or expose private keys. Never share a recovery phrase or private key.

## License

BTC source code and project assets are proprietary, subject to the license-history notice in [LICENSE](LICENSE). Earlier MIT grants are not retroactively revoked. Viewing a public repository does not itself grant a new reuse license. See [the licensing and official-app security policy](docs/PROPRIETARY_LICENSE_AND_OFFICIAL_APP_SECURITY.md).

## Virtual network participation units

The approved design direction uses virtual participation accounting. Existing source modules retain the historical VFH/VFD engineering names; V-SHA256 is the proposed app-side scheduler as protocol-accounted participation units. They are intended to inform verifiable block-proposer eligibility and network-node participation assessment. They are virtual accounting units, not physical proof-of-work hashes, do not create extra blocks, and do not grant BFT voting power. Their formulas and numeric parameters remain unset; see [VIRTUAL_POF_UNITS_V1.md](docs/VIRTUAL_POF_UNITS_V1.md).


## Virtual mining engine: V-SHA256

The project direction introduces **V-SHA256 (Virtual SHA-256)** as a lightweight, app-side participation scheduler. It is not the SHA-256 cryptographic hash function, does not perform Bitcoin-style proof-of-work, and does not prove computational work. It may maintain virtual shares and adapt a participation threshold called virtual difficulty. Nodes must independently verify eligibility, replay protection, proposer selection, block validity, and BFT finality. V-SHA256 alone provides no consensus security and must never be described as replacing cryptographic hashing or BFT.
