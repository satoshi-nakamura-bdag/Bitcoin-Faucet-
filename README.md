# Bitcoin Network (BTCN)
## Presence protocol v1 — development draft

Bitcoin Network is an independent peer-to-peer electronic cash project, not Bitcoin (BTC).

The native asset is BTCN, with eight decimal places and a maximum supply of 21,000,000 BTCN. Each finalized 600-second epoch distributes up to 50 BTCN in total, equally among eligible unique devices. Integer remainders are assigned by canonical device rank. Empty epochs issue nothing. All issuance counts toward the cap. Legacy allocations and halving require explicit reconciliation before genesis.

Device eligibility requires authenticated, replay-resistant epoch proofs. Hardware attestation is a proposed anti-abuse measure, not proof of absolute device uniqueness. Presence rewards do not establish consensus. A BFT finality mechanism must authenticate the eligible set and ledger transitions; validator admission and fault assumptions remain open.

Transactions target ML-DSA-65 signatures, zero fees, deterministic validation and independently replayable ledger history. Rate limits and resource bounds must prevent free-transaction spam. Android biometric confirmation authorizes local signing, not network consensus. Wallet and presence mining are integrated into one Android application, with separate internal security boundaries. The application includes balance, send, receive, biometric authorization, participation status, transaction history and independently verified global ledger views. It connects automatically to authenticated reachable peers.

Clients must discover reachable peers automatically, authenticate the network and synchronize verified history. Loopback addresses cannot provide public connectivity. Bootstrap infrastructure and recovery tests are required.

The historic 2009 gold coin is the visual reference; BTCN branding must distinguish this independent project.

## Release gates
Reward integration, device eligibility, consensus, ledger, peer discovery, Android clients, and multi-node CI must pass before Testnet release. Mainnet requires independent security review. Existing legacy modules and documents are migration inputs, not normative v1 rules. No production readiness or quantum-security claim is made.

See [whitepaper](docs/WHITEPAPER.md). Build with CMake and run CTest. Legacy modules remain under migration.
