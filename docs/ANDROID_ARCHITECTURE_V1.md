# Bitcoin Network — Unified Android Architecture V1

Status: implementation specification, not a completed client.
Reference: user-provided JEVA screenshots, December 19, 2026. Observable UI behavior is a reference, not evidence of JEVA's internal security implementation.

## Protocol
- BTCN, eight decimal places, maximum 21,000,000 BTCN.
- Up to 50 BTCN per finalized 600-second epoch, shared among eligible unique devices; canonical integer remainder allocation.
- Zero transaction fees; deterministic validation and bounded resource use.
- ML-DSA-65 transaction and presence signatures. No silent fallback.
- Genesis allocations must be reconciled before launch.

## Unified Android application
Use original 2009 Bitcoin gold BC coin as visual reference with distinct BTCN branding and original assets.
- Home: verified balance, public address, private key reveal/export with authentication, language, notification preferences, backup warning and confirmed local wallet removal.
- Mining: epoch, countdown, eligible miner count, total reward, estimated share, issued and remaining supply, start/stop, automatic participation, original mining animation, verified participant status.
- Send: destination, amount, biometric or secure device credential authorization, signed transaction submission, pending/finalized/rejected status.
- Activity: rewards and transfers, timestamps, epoch identifiers, 20 entries per page.
- Friends: public signed chat, friend requests by address, accept/remove/block, end-to-end encrypted private messages. Separate chat transport and storage from financial consensus. Public messages need abuse controls.
- Global Ledger: finalized transfers, rewards, supply, total balances, volume, pagination and local verification status. Show rejected submissions separately from finalized records.

## Device identity and wallet security
One eligible physical device per epoch is the admission objective, independent of wallet count.
Generate a non-exportable device authentication key in Android Keystore, hardware-backed where supported. Verify attestation challenge, trust chain, security level and app identity where available. Bind admission to the registered ML-DSA-65 presence public key and authorized reward address. Store software ML-DSA-65 private keys encrypted under Keystore-protected wrapping keys; do not assume Android hardware supports ML-DSA.
A Keystore key alone does not prove physical uniqueness. Define admission, key rotation, reinstall recovery, revocation, device migration and abuse resistance before enabling rewards. Avoid raw hardware identifiers and permanent tracking where possible. Unsupported attestation must not silently bypass eligibility.
Use fresh chain-bound epoch proofs, canonical deduplication, finalized registry and replay rejection. A device may not receive multiple rewards through multiple wallets. Wallet recovery must not create extra device eligibility.

## Data flow
Android UI -> local wallet and verifier -> authenticated network transport -> reachable BTCN peers -> consensus and finalized ledger -> independently verified client state -> UI.
Discover peers automatically using authenticated bootstrap configuration. No manual IP screen, fabricated peers or public localhost assumption. GitHub Actions is CI, not permanent network hosting.
Never derive spendable balance from a countdown, remote balance alone or unfinalized participation. Bind reward destination and amount to consensus commitment. Persist ledger and issuance atomically; verify history from trusted genesis or authenticated checkpoints.
Continuous mining requires Android lifecycle-aware execution and explicit user consent; background scheduling is not guaranteed every ten minutes.

## Release gates
1. Mandatory ML-DSA-65 positive and negative tests.
2. Device admission, duplicate and replay tests, including reinstall and wallet switching.
3. Reward conservation, cap, address binding and zero-fee transaction validation.
4. BFT finality, ledger persistence and independent replay.
5. Three independent nodes, discovery, sync, disconnect/restart/recovery.
6. Android build, biometric/credential authorization, backup and real-network end-to-end tests.
7. Signed Testnet APK only after gates pass; independent security review before Mainnet.

No JEVA infrastructure, private code or user addresses are reused.
