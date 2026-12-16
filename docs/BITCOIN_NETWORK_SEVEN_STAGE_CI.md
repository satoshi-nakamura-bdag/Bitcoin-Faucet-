# Bitcoin Network — Seven-Stage Completion CI

Workflow: `.github/workflows/bitcoin-network-seven-stages.yml`

This pipeline is deliberately fail-closed. It does not label a build or a localhost test as a functioning public network, and it never launches Mainnet.

## Seven required stages

1. **Node core:** GCC/Clang release builds, complete CTest suite, and ASan/UBSan.
2. **Android node runtime:** build both apps and require an embedded node foreground service in each app.
3. **Peer discovery:** codec regression plus live addr/getaddr discovery and reconnect integration.
4. **Chain synchronization:** block/transaction P2P transfer, persistent chainstate, and end-to-end integration.
5. **PoN / virtual V-SHA256:** deterministic participation verification, replay/Sybil controls, and reward consensus tests. V-SHA256 is virtual participation accounting, not real SHA-256 proof-of-work.
6. **BFT finality:** complete state-machine tests for rounds, quorum, view changes, locking, equivocation, persistence, and multi-node finality.
7. **Soak and security:** restart/resync soak, independent public-network and real-device evidence, security review, and operational recovery acceptance.

## Current known blockers

At workflow creation, the repository contains native node and protocol primitives, a peer-address codec, a localhost header-sync test, Android APK build configuration, and experimental BFT certificate primitives. It does **not** yet contain the required embedded Android node service, live P2P peer discovery integration, P2P block/transaction sync integration, complete PoN consensus tests, complete BFT state-machine tests, or independent public-network/security acceptance evidence.

The corresponding gates intentionally fail with explicit messages until those implementations and tests are committed. This is a truthful completion tracker, not a fake green pipeline.

## Execution

Run manually from GitHub Actions and choose 10, 30, 60, or 120 minutes for the final soak. Pushes, pull requests, and a six-hour schedule also trigger the pipeline.

A successful run is necessary but not sufficient for Mainnet. Real-device testing, independent operator participation, security review, and explicit release authorization remain mandatory.
