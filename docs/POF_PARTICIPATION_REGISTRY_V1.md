# PoNP Participation Registry and Snapshot V1

## Scope

The PoNP participation registry is an in-memory admission index for already verified participation events. A caller-provided verifier must validate the evidence against the active protocol rules before an event is recorded. The registry itself does not define VFH units, VFD formulas, VShare proof semantics, Sybil resistance, rewards, or proposer selection.

## Replay rules

An event is identified within a chain and epoch. The registry rejects either a repeated event ID or a repeated (subject ID, nonce) pair, including attempts to reuse a nonce across participant and network-node roles. Chain ID and epoch scope these uniqueness rules. The role is retained in the canonical record for later accounting.

Registry calls are single-threaded. The current in-memory admission lookup is linear and therefore is a prototype, not a high-throughput production index.

## Snapshot format

Snapshot V1 uses the eight-byte magic `BTCFPOF1`, a little-endian uint64 record count, and fixed-size 137-byte records containing chain ID, subject ID, event ID, nonce, little-endian epoch, and one-byte role. Records are sorted canonically by chain ID, epoch, subject ID, nonce, and event ID. A 32-byte double-SHA-256 checksum covers the header and records.

The loader validates exact file size, magic, checksum, count bounds, canonical ordering, nonzero identifiers, supported roles, and event-ID uniqueness within each chain/epoch. Canonical ordering also makes duplicate subject/nonce pairs adjacent, so they are rejected. The saver writes a same-directory temporary file with owner-only permissions, fsyncs it, then atomically renames it into place.

## Recovery and limitations

A successfully loaded snapshot restores the replay-protection index and continues rejecting previously accepted events. The snapshot does not prove that the records came from valid finalized blocks; production nodes must rebuild or authenticate the registry against canonical chain history or a consensus-committed state root. Snapshot replacement is not a write-ahead log and does not provide block undo, reorganization handling, multi-process locking, or directory-fsync guarantees.

No production consensus may trust a standalone snapshot without a separately specified authenticated checkpoint and recovery policy. VFH accounting and BFT validator voting remain separate.
