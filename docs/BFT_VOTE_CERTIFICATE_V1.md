# BFT Vote and Certificate Primitive V1

## Status

Experimental signed-vote and certificate-verification primitive. It is not a
complete BFT consensus engine and must not be used to finalize Mainnet blocks.

## Vote binding

The fixed-width vote fields serialize to 209 bytes: chain ID (32), height (8), round (8), step (1), block ID (32), validator ID (32), public key (32), and signature (64). The canonical wire serializer and decoder now implement this exact field order and reject any payload whose length is not exactly 209 bytes. Decoding also verifies the Ed25519 signature and clears the destination structure on failure.

Vote signing and verification reject zero chain IDs, block IDs, validator IDs,
and public keys. A failed signing attempt clears the vote signature output.

Votes are Ed25519-signed over the domain `BTCF-BFT-VOTE-V1`, chain ID,
height, round, step, block ID, and validator ID. The public key in each vote
must match the signing seed during signing and must match the configured
validator entry during certificate verification.

## Certificate checks

The verifier rejects invalid signatures, unknown validators, duplicate
validator IDs, and votes that disagree on chain, height, round, step, or block
ID. The caller supplies the validator set and required vote count.

## Explicitly unresolved

This primitive does not define validator admission or set transitions,
quorum policy, >2/3 arithmetic, prevote/precommit state machine, NIL vote
semantics, timeouts, round changes, locking rules, equivocation evidence,
network transport, persistence, or liveness/safety assumptions. Those require
a full protocol specification and adversarial multi-node testing.
