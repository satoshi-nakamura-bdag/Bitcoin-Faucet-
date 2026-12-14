# BTCF Transaction Encoding V1 (Engineering Primitive)

**Status:** Deterministic serialization and bounded deserialization are implemented and tested. This document does not declare a finalized Mainnet transaction authorization or script-consensus standard.

## Encoding

Transactions are serialized in little-endian field order:

1. Version: 4 bytes, non-zero.
2. Input count: canonical Bitcoin CompactSize integer.
3. Each input: previous transaction ID (32 bytes), previous output index (4 bytes), unlocking-data length (CompactSize), unlocking data, sequence (4 bytes).
4. Output count: canonical CompactSize integer.
5. Each output: amount in base units (8 bytes), locking-data length (CompactSize), locking data.
6. Lock time: 4 bytes.

The transaction identifier is double-SHA-256 of the serialized bytes. The current format has a 1 MiB maximum transaction size, at most 1,000 inputs and 1,000 outputs, and at most 10,000 bytes per unlocking or locking data field.

## Canonical parsing

The deserializer:
- Rejects non-canonical CompactSize encodings.
- Requires non-zero input and output counts within protocol bounds.
- Requires caller-provided input/output arrays and script storage; it performs no allocation.
- Rejects insufficient capacities, truncated fields, oversized scripts, trailing bytes, duplicate outpoints, zero-valued outputs, and output totals above the maximum supply.
- Returns script pointers into the caller-owned script-storage buffer. The caller must keep that buffer alive while using the decoded transaction.

The parser clears the output transaction structure before parsing. On failure, caller-provided arrays and script storage may contain partial decoded data and must not be treated as valid.

## Explicitly not finalized

This encoding primitive does not define:
- BTCF Mainnet/Testnet chain parameters or network magic.
- Script opcodes, script execution, or standard locking templates.
- Transaction signature-hash construction or signature authorization rules.
- Fee policy, mempool policy, coinbase/reward transaction rules, or block-level contextual validation.
- SegWit, witness data, script versioning, or future extension semantics.

The existing secp256k1 DER low-S digest-signing function is not by itself a transaction-signing protocol. Do not sign or broadcast transactions as Mainnet-valid until the missing authorization and contextual validation rules are specified, implemented, and independently reviewed.
