# BTCF Cryptographic Primitives V1

## Scope

This module provides an Ed25519 primitive for deterministic key derivation, signing, and signature verification. It is a low-level building block, not a wallet, address format, transaction format, or complete post-quantum solution.

## Key handling

- Private input is a 32-byte Ed25519 seed.
- Public keys are 32 bytes.
- Signatures are 64 bytes.
- The caller owns the seed. The library does not persist or retain it.
- Wallet implementations must generate seeds with a cryptographically secure random number generator, protect them using platform secure storage where available, and never send seeds or recovery material to servers.
- Production wallet code should minimize seed lifetime in memory and use explicit secure-erasure routines.

## Signing domain separation

This primitive signs the exact byte string supplied by its caller. Protocol layers must define canonical, versioned, domain-separated signing preimages before using it for transactions, claims, validator messages, or wallet challenges. Do not sign ambiguous concatenated fields.

## Post-quantum roadmap

Ed25519 is a classical elliptic-curve signature scheme and is not post-quantum secure. The BTCF protocol must retain algorithm agility and define a reviewed hybrid migration before claiming post-quantum protection. No PQ signature implementation is claimed by this module.

## Verification

The test suite includes the empty-message Ed25519 test vector from RFC 8032 and rejects modified messages and signatures.
