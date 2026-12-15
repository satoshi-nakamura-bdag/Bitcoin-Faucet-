# BTCN BFT Commit Gate V1

Status: experimental deterministic commit gate; not a complete BFT consensus engine.

## Behavior

The gate is anchored to an explicitly supplied genesis header, chain ID, and validator set. It accepts a candidate block only when:

1. The block header is structurally valid.
2. The candidate directly extends the current in-memory tip by height and parent hash.
3. The candidate header hash is the block ID named by every supplied vote.
4. Every vote is a signed PRECOMMIT for the same chain, height, round, and block ID.
5. The votes belong to distinct members of the configured validator set.
6. The certificate contains strictly more than two thirds of the configured validator count.

On success, the in-memory committed tip advances atomically. Rejected certificates leave the tip unchanged.

## Deliberate boundaries

- Validator-set admission, rotation, and governance are external and not implemented.
- The gate verifies certificates; it does not run proposer scheduling, collect prevotes, manage rounds, or broadcast votes.
- The committed tip now has an atomic, checksummed local snapshot bound to the configured chain ID, genesis hash, and ordered validator-set fingerprint. Recovery rejects checksum corruption and mismatched chain identity. The snapshot is local state recovery, not a substitute for replaying/verifying the full block history or an authenticated remote checkpoint.
- The gate is not yet wired into a complete node block-import pipeline or P2P block synchronization.
- The legacy V1 BFT vote encoding and cryptographic domain are unchanged.
- The gate does not activate PoNP participation weight or rewards.

This module is a bridge between the existing signed BFT certificate primitive and sequential block-header commits. It is not sufficient for Mainnet.
