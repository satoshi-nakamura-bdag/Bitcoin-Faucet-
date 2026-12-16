# BTCF Hybrid BFT Vote V2 (Experimental)

**Status:** Experimental hybrid vote/certificate primitive. Not activated, not a complete BFT state machine, and not Mainnet-ready.

## Cryptographic construction

BFT V1 remains unchanged and uses Ed25519. This separate V2 format requires both Ed25519 and ML-DSA-65 (FIPS 204) signatures. Both signatures cover the same domain-separated message:
- Domain: `BTCF-BFT-HYBRID-VOTE-V2`
- Chain ID, height, round, step, block ID, validator ID
- Ed25519 public key

An all-zero block ID is the canonical NIL target for either PREVOTE or
PRECOMMIT. NIL votes may form a same-target certificate but do not identify a
candidate block and do not themselves finalize one.
- Exact DER-encoded ML-DSA public key and its length

The validator membership record binds validator ID to both public keys. Verification rejects a classical-only vote, mismatched key pair, altered context, duplicate validator ID, or vote outside the supplied validator set.

## Canonical wire encoding

All integers are unsigned little-endian. Trailing bytes are forbidden.

| Field | Size |
|---|---:|
| Magic `BTCFBFT2` | 8 |
| Version (2) | 2 |
| Step (prevote=1, precommit=2) | 1 |
| Reserved (zero) | 1 |
| Chain ID | 32 |
| Height | 8 |
| Round | 8 |
| Block ID | 32 |
| Validator ID | 32 |
| Ed25519 public key | 32 |
| ML-DSA public DER length | 2 |
| ML-DSA public DER | 1..4096 |
| Ed25519 signature | 64 |
| ML-DSA signature length | 4 |
| ML-DSA signature | 1..4096 |

The fixed portion is 226 bytes excluding the variable DER key and ML-DSA signature. Maximum encoded size is 8,418 bytes. Decoders validate exact lengths, version, reserved byte, step, both signatures, and absence of trailing bytes.

## Certificate primitive

The verifier checks every hybrid signature, requires a common chain/height/round/step/block target, matches both public keys and validator ID against the supplied validator set, rejects duplicate validator identities, and applies the caller-supplied required vote count.

It does not define quorum policy, weighted voting, validator admission or transitions, timeouts, view changes, locks, equivocation evidence, persistence, or the complete BFT state machine.

## Compatibility and activation

- BFT V1 keeps its 209-byte wire layout and cryptographic domain; all-zero
  block IDs are now explicitly interpreted as NIL vote targets.
- V2 has a distinct magic/version; V1 peers must not parse it as V1.
- No activation height/epoch or peer version negotiation is defined.
- This experimental module does not change Mainnet consensus rules.
- VFH/PoF proposer weight is separate from BFT validator voting power.

## Production requirements

Independent cryptographic review; FIPS 204 test vectors and cross-implementation interoperability; canonical DER/key registration and rotation policy; complete BFT state machine and persistence; fuzzing/resource-exhaustion testing; Android provider/performance testing; explicit network upgrade and downgrade protection. This module alone does not make BTCF quantum-resistant.
