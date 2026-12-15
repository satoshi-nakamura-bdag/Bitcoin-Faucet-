# BTCF P2P Inventory Payload V1

## Wire format

An inventory payload begins with a canonical Bitcoin-style CompactSize item count, followed by exactly that many fixed-width 36-byte entries:

- Type: unsigned 32-bit little-endian integer.
- Hash: 32-byte transaction ID or block ID.

Supported type values are 1 for transaction and 2 for block. The current maximum is 50,000 items per message. Empty inventories, unknown types, duplicate (type, hash) pairs, non-minimal CompactSize encodings, truncation, trailing bytes, and insufficient caller capacity are rejected. Encoders sort a bounded copy into canonical order (type, then lexicographic hash); decoders require strictly increasing canonical order. This keeps duplicate detection O(n log n) during encoding and O(n) during decoding rather than quadratic scans at the 50,000-item limit.

The same payload codec can be used by inv and getdata command handlers. This module does not define request scheduling, outstanding-request limits, not-found behavior, orphan handling, block ordering, or relay policy.

## Security boundary

Inventory entries are untrusted identifiers, not proof that the object exists or is valid. A node must apply per-peer request limits, deduplicate outstanding requests, validate returned objects independently, and avoid allocating based solely on an advertised count. This codec uses caller-owned bounded arrays and imposes the 50,000-item cap.

## Command integration

The canonical payload is now exposed through the `inv`, `getdata`, and `notfound` command helpers documented in [P2P_INVENTORY_MESSAGES_V1.md](P2P_INVENTORY_MESSAGES_V1.md). This does not implement request scheduling or object serving.
