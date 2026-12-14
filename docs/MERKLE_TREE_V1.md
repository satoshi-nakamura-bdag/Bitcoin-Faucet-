# BTCF Merkle Tree V1

**Status:** Implemented as a deterministic hashing primitive; transaction consensus rules remain incomplete.

## Hash construction

The tree accepts an ordered sequence of 32-byte transaction identifiers. It uses single SHA-256 with separate ASCII domain tags:

- Leaf: `SHA256("BTCF-MERKLE-LEAF-V1" || txid)`
- Parent: `SHA256("BTCF-MERKLE-NODE-V1" || left || right)`

Domain strings are encoded as their exact ASCII bytes without a terminating NUL byte. Child order is significant: left precedes right.

## Odd levels and empty trees

When a level has an odd number of nodes, its final node is duplicated as the right child. An empty tree is rejected; the block layer must define its own canonical empty-transaction representation before blocks can be validated.

The transaction identifier input order is preserved. This function does not sort transaction IDs.

## Memory and limits

The caller provides scratch storage of at least `transaction_count * 32` bytes. The implementation reduces hashes in place and does not allocate memory dynamically. It rejects zero transactions, null pointers, multiplication overflow, and undersized scratch buffers.

## Security and consensus limitations

This is not yet a complete transaction commitment specification. Transaction serialization, txid construction, duplicate transaction rejection, transaction ordering rules, block transaction limits, and proof-of-inclusion formats must be specified by the transaction and block-validation layers. Do not treat a Merkle root alone as proof that transactions are valid.
