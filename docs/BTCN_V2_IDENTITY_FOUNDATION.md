# BTCN V2 Protocol Identity Foundation

## Purpose

This document establishes the internal namespace for the independent Bitcoin
Network project:

- Network name: Bitcoin Network
- Internal protocol namespace: BTCN
- Participation consensus name: Proof of Network Participation (PoNP)
- Participation engine name: V-SHA256

The public ticker BTC is already associated with Bitcoin. Wallets, explorers,
and exchanges must use an unambiguous network identifier and must not imply
that this project is the original Bitcoin network.

## Compatibility boundary

This foundation does not rewrite V1 transaction serialization, block headers,
cryptographic domain tags, storage magic values, address prefixes, or existing
wallet files. Those formats remain unchanged until a separately versioned
migration is specified and tested.

## Consensus boundary

V-SHA256 is an identifier for the planned virtual participation engine. This
change does not implement a SHA-256 proof-of-work algorithm and does not start
CPU/GPU mining. It does not activate participation rewards or grant validator
membership, stake, or BFT voting power.

BFT finality remains a separate protocol responsibility. Participation event
eligibility, authenticated event provenance, replay protection, Sybil threat
model, epoch rules, deterministic randomness, difficulty adjustment, reward
accounting, and persistent state must be specified and independently tested
before V-SHA256 can influence consensus or issuance.

## Implementation status

This commit adds compile-time identity constants and a unit test only. It is
not a Mainnet activation, a completed protocol migration, or a production
wallet release.
