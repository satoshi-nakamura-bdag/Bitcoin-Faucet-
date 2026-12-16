# BTCN Full-Block Envelope V1

Status: bounded transport/codec milestone; not a complete block-consensus specification.

## Canonical envelope

The V1 envelope is little-endian and contains:

| Field | Size |
| --- | ---: |
| Existing BTCF block header V1 | 116 bytes |
| Transaction count | 4 bytes, unsigned |
| For each transaction | 4-byte length followed by canonical transaction V1 bytes |

The transaction count must be between 1 and 4096. Each transaction length must be non-zero and no greater than the existing 1 MiB transaction limit. The complete envelope must not exceed 4 MiB, matching the current P2P maximum payload. The decoder rejects truncation, trailing bytes, capacity exhaustion, malformed transactions, and non-canonical transaction encodings.

The decoder writes into caller-owned transaction, input, output, and script arrays. It does not allocate the decoded transaction graph. Script pointers in the decoded transactions refer into the caller-provided script buffer.

## Checks performed

- The existing V1 block header must be structurally valid.
- Every transaction must pass the existing canonical transaction decoder and structural checks.
- Transaction IDs are recomputed from canonical serialized transaction bytes.
- The ordered transaction-ID list must match the header's existing domain-separated Merkle commitment.
- Bounds are checked before each transaction decode and before accepting the complete envelope.

## Explicit non-goals

This envelope is not a block-validity or consensus decision. It does not yet define or verify:

- Coinbase/reward transaction structure or subsidy limits.
- Input authorization scripts, signature-hash rules, or script execution.
- Duplicate transaction IDs across a block or cross-transaction double-spends.
- Fee accounting, block weight, transaction ordering policy, or timestamp rules.
- PoNP participation evidence, proposer eligibility, issuance, or reward allocation.
- BFT certificates, validator-set transitions, finality, fork choice, or reorganization.
- Persistent full-block storage, block download/relay, or UTXO chainstate application.

The codec is an independently testable building block for a later block-import pipeline. Do not advertise it as full block validation, a public Testnet, or Mainnet readiness.
