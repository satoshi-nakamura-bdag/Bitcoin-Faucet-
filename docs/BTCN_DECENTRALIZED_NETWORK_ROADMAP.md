# BTCN Decentralized Network Integration Roadmap

Status: active engineering plan. This document does not declare Testnet or Mainnet launched.

## Deployment model

Bitcoin Network is designed as a peer-to-peer network. Wallet and Miner clients must connect to BTCN peers directly; a centrally operated HTTPS health service is not a network dependency. Nodes may be run by independent participants. Optional bootstrap peers may help a new client discover peers, but they must not be a single point of consensus, transaction validation, balance truth, or reward accounting.

## Current verified foundation

- The `btcn_node` process accepts inbound TCP peers and dials explicitly configured outbound peers.
- Peers negotiate BTCN protocol version, chain ID, and genesis hash.
- Peers exchange `verack` and handle `ping`/`pong`.
- A local three-process ring test verifies transport handshakes.
- The CI matrix builds with GCC and Clang in release and sanitizer profiles.

These checks prove transport connectivity only. They do not prove chain synchronization, block or transaction relay, mempool correctness, consensus, rewards, or wallet balances.

## Required implementation sequence

1. Define and freeze distinct Testnet and Mainnet network magic, chain IDs, genesis configurations, address prefixes, and activation parameters. Never reuse a development identity for Mainnet.
2. Extend the node message dispatcher to serve and relay canonical headers, blocks, and transactions. Enforce bounded requests, timeouts, peer scoring, duplicate suppression, and request expiry.
3. Implement deterministic block validation, persistent chainstate, UTXO application, reorganization policy, and crash-safe recovery.
4. Integrate the BFT commit gate into the only block-import path. Implement validator-set lifecycle, rounds, vote relay, quorum verification, and restart-safe safety state.
5. Specify and implement PoNP event provenance, anti-replay, Sybil controls, epoch rules, deterministic accounting, reward issuance, and state commitments. Paid device profiles must not create consensus or validator authority.
6. Add direct P2P client connectivity to Wallet and Miner. Wallet must verify balance proofs or independently validate relevant chain data; Miner must submit authenticated participation events and display only node-verified results. Neither app may treat a health ping as proof of sync or reward.
7. Run a public multi-operator Testnet with adversarial, restart, partition, upgrade, and recovery testing. Publish genesis/config hashes and reproducible node builds.
8. Complete independent security review and resolve all critical/high findings before Mainnet genesis and activation.

## Testnet bootstrap CI

The `BTCN P2P Testnet Bootstrap` workflow builds the node and runs the local three-node transport smoke test. It is deliberately named a bootstrap test: until steps 2–6 are implemented and tested, it must not be represented as a consensus-capable Testnet.

## Mainnet release gate

Mainnet must remain disabled until all required implementation steps are complete, the final genesis and network parameters are explicitly approved, independent operators can synchronize and validate the same chain, and the release candidate passes the full CI and security gates. No central server is required for the decentralized network design.
