# BTCF UTXO Ledger Primitive

## Scope

The UTXO ledger is a correctness-first in-memory set of unspent transaction outputs. Each entry is identified by a transaction ID and output index and stores an integer amount plus opaque locking data.

## V1 API

- Create and destroy a ledger.
- Add an output, optionally with opaque locking data.
- Query and spend an unspent output.
- Apply a transaction after validating referenced inputs, checking value conservation, obtaining authorization approval for every input, and preallocating output storage.
- Return the transaction fee as input value minus output value.
- Save and load a deterministic, checksummed snapshot.

## Transaction application

The btcF_utxo_ledger_apply_transaction function performs a preflight phase before changing the ledger:
1. Validate transaction structure.
2. Reject missing or duplicate inputs.
3. Sum input and output amounts with supply-bounded arithmetic.
4. Reject outputs exceeding inputs.
5. Invoke the caller-provided authorization callback for every input, passing the previous output amount and locking data.
6. Reject output outpoint collisions and preallocate output script buffers and ledger capacity.
7. Only after all checks and allocations succeed, remove inputs and insert outputs.

The callback is an integration boundary, not a built-in script engine. It must not be replaced with unconditional approval in production. Transaction signature-hash format, script language, signature verification policy, coinbase/PoF reward path, and consensus rules remain unspecified.

## Atomic ordinary-transaction block application

The experimental `btcF_utxo_ledger_apply_block` API accepts a structurally valid
BTCF block-envelope V1 and applies its transactions in block order to a deep
copy of the current in-memory ledger. This permits a later transaction in the
same block to spend an output created by an earlier transaction. The original
ledger is replaced only after every transaction and authorization callback
succeeds; a failure in a later transaction leaves the original ledger and
reported fee output unchanged.

This API deliberately handles ordinary fee-paying transactions only. It has
no coinbase or PoNP issuance path, reward/subsidy checks, script engine,
persistent block/undo journal, BFT certificate verification, or consensus
activation. It is a tested atomic state-transition primitive, not a complete
block connector or Mainnet validation rule.

## Snapshot format and durability

Snapshot V1 uses the eight-byte magic BTCFUTX1, a little-endian 64-bit entry count, and entries sorted lexicographically by transaction ID then output index. Each entry contains the 32-byte transaction ID, 32-bit output index, 64-bit amount, 32-bit locking-data length, and locking-data bytes. A 32-byte double-SHA-256 checksum covers the header and all entries.

Saving writes a same-directory temporary file with owner-only permissions, flushes it to the operating system with fsync, and atomically renames it over the destination. Loading validates the magic, checksum, count and size limits, strict canonical ordering, amounts, and duplicate outpoints before returning a ledger. Snapshot files are limited to 64 MiB and one million entries.

The snapshot is a standalone chainstate primitive. It does not yet provide a write-ahead log, crash-recovery journal, block undo records, chain reorganization support, multi-process locking, or directory-fsync durability guarantees. Production node storage must add those facilities and test power-loss behavior.

## Limitations

This is not a persistent indexed database, mempool, block connector, consensus engine, or reorganization-aware chainstate. The callback interface does not itself prove authorization. No production or Mainnet use is permitted until a normative script/signature model, crash-safe transactional storage, undo/reorg support, and adversarial testing are complete.
