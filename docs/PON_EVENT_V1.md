# BTCN PoN Authenticated Event V1

**Implementation status:** Signed event envelope and deterministic verification are implemented as a protocol primitive. Consensus accounting is not activated.

## Canonical event fields

The fixed-width event contains:
- chain identifier (32 bytes)
- participant identifier (32 bytes), defined as SHA-256 of the Ed25519 public key
- event identifier (32 bytes)
- nonce (32 bytes)
- epoch (uint64 little-endian)
- role (participant or network node)
- evidence commitment (32 bytes)
- Ed25519 public key (32 bytes)
- Ed25519 signature (64 bytes)

The signature covers the domain string `BTCN-PON-EVENT-V1` and all event fields through the evidence commitment. The wire encoding is exactly 265 bytes. Decoding rejects a wrong size, wrong chain, epoch outside the caller-supplied accepted window, invalid role, zero required identifiers, mismatched participant identifier, and invalid signature.

## Security boundary

This envelope authenticates possession of the signing key and binds an event to a chain and epoch. It does not prove that a unique physical phone exists, that the claimed evidence is true, or that a participant is Sybil-resistant. The evidence verifier must be implemented by the consensus rules before events can earn virtual shares.

## Not yet specified or activated

- Canonical evidence semantics and independent evidence verification
- Device/account uniqueness and Sybil-resistance assumptions
- VFH, VFD and VShare definitions and deterministic accounting
- Difficulty/rate controller, limits and retarget windows
- Replay registry integration with block validation and durable consensus state
- Reward calculation, issuance constraints and block reward integration
- Proposer selection and unbiased randomness

V-SHA256 remains a virtual participation accounting concept. No real SHA-256 proof-of-work or CPU/GPU mining is performed.
