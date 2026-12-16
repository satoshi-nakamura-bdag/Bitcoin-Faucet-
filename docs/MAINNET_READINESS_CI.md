# BTCN PoN to Mainnet CI

The `BTCN PoN to Mainnet Readiness Pipeline` is a long-running validation pipeline, not an automatic Mainnet launcher.

## Triggers

- Pushes and pull requests affecting protocol, node, Android, tests, or documentation on the active development branches.
- Scheduled run every six hours.
- Manual run with a 10, 30, 60, or 120 minute repeated multi-node integration soak.

## Stages

1. GCC and Clang release builds.
2. GCC and Clang AddressSanitizer/UndefinedBehaviorSanitizer builds.
3. Complete native CTest suite.
4. Three-node P2P transport integration and regression suite.
5. Android wallet and miner debug APK compilation and SHA-256 artifact manifest.
6. Optional extended P2P soak.
7. Fail-closed Mainnet readiness report.

## Important release boundary

A successful CI run proves only the checks that actually ran. It does not prove global peer discovery, real Android-to-Android connectivity, PoN Sybil resistance, complete block validation, BFT safety/liveness, or production readiness.

The readiness report deliberately remains **BLOCKED** until the listed protocol, security, operational, and human-approval gates are independently completed. CI must never manufacture a Mainnet genesis, deploy public infrastructure, or declare consensus safe merely because compilation succeeded.

The Android APKs produced here are debug artifacts. They are not signed production releases and are not evidence that the embedded node runtime is complete.
