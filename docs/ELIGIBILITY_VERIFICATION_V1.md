# Eligibility Verification Module

## Scope

The C module provides a bounded claim envelope and an in-memory replay/duplicate
registry. It enforces at most one accepted claim for a participant within the
same chain and epoch. A caller-supplied verifier callback is responsible for
validating the actual cryptographic credential or proof.

This is deliberately not an identity system and does not select a credential
issuer, proof system, privacy model, epoch length, or Sybil-resistance policy.

## Claim fields

- 32-byte chain identifier.
- 32-byte participant identifier (protocol-defined pseudonymous identifier).
- 64-bit epoch number.
- 32-byte nonzero claim nonce.
- Proof bytes, from 1 through 65,536 bytes.

The module rejects missing fields, all-zero chain/participant/nonce identifiers,
empty proofs, and oversized proofs. It checks for an already accepted
(chain, epoch, participant) tuple before invoking the verifier. A rejected proof
does not consume the participant's epoch slot.

## Verification contract

The callback must perform deterministic protocol-level proof validation. It
must not trust client-supplied eligibility flags or an unauthenticated server
response. The callback should bind the proof to the chain identifier, epoch,
participant identifier, nonce, and any credential expiry/revocation semantics
defined by the eventual protocol.

No production cryptographic proof format is implemented by this module.

## State and limitations

- Registry is in-memory, single-threaded, and capped at 1,000,000 records.
- It is not persistent and is not safe for concurrent calls.
- A validating node must reconstruct accepted claims from validated consensus
  history after restart. A future persistent state format must be deterministic
  and crash-safe.
- The current linear duplicate lookup is O(n); replace it with an indexed,
  persistent structure before large-scale operation.
- This module does not prove one-human-one-account, detect VPN/proxy use,
  establish real-world identity, select block proposers, generate randomness,
  or implement BFT finality.
- The nonce is required as a claim field for replay-domain binding by future
  proof schemes; current duplicate prevention is keyed by chain, epoch, and
  participant, not nonce alone.

## Tests

The test suite covers accepted claims, same-epoch duplicate rejection despite
a changed nonce, acceptance in a later epoch, proof rejection, and proof-size
bounds.
