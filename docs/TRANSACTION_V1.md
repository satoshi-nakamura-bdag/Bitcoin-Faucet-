# BTCF Transaction V1

## Model
BTCF uses a Bitcoin-style UTXO transaction model. Each input references a previous transaction output by its 32-byte transaction identifier and output index. Outputs carry integer base-unit amounts and opaque locking data; inputs carry opaque unlocking data.

This is an initial canonical serialization primitive. It does not yet define a complete script language, address encoding, signature preimage, fee policy, coinbase transaction, or consensus rules.

## Wire format
All fixed-width integers are little-endian. Variable byte strings and input/output counts use Bitcoin-style CompactSize with minimal encodings.

1. Version: unsigned 32-bit integer.
2. Input count: CompactSize.
3. Each input: previous transaction ID (32 bytes), previous output index (u32), unlocking-data length (CompactSize), unlocking data, sequence (u32).
4. Output count: CompactSize.
5. Each output: amount (u64 base units), locking-data length (CompactSize), locking data.
6. Lock time: unsigned 32-bit integer.

The transaction identifier is SHA256(SHA256(serialized_transaction)).

## Initial structural limits
- At most 1,000 inputs and 1,000 outputs.
- At most 10,000 bytes per unlocking or locking data field.
- At most 1 MiB serialized transaction size.
- Output amounts must be nonzero and cannot exceed the 21,000,000 BTCF cap.
- Aggregate output value cannot exceed the supply cap.
- Duplicate outpoints inside one transaction are rejected.

## Validation boundary
The current primitive checks structure, serialization size, duplicate input references, and output amount bounds. It does not prove that referenced UTXOs exist or remain unspent, that inputs are authorized, that input value covers output value, or that fees are valid. Those checks require the UTXO ledger and finalized script/signature rules.

Unlocking and locking data are opaque byte strings. No executable script semantics are implied. Ed25519 is not yet wired into transaction authorization; transaction signing must use a versioned domain-separated preimage and remain algorithm-agile for the post-quantum roadmap.

## Unresolved
- Script language and standard output templates.
- Signature preimage and signing modes.
- Coinbase and PoF reward transaction format.
- Fee calculation and relay policy.
- UTXO database format and reorganization behavior.
- Address format and checksum.
- Post-quantum signature migration.
