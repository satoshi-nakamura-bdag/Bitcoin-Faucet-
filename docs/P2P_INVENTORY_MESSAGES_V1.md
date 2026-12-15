# BTCF P2P Inventory Messages V1

## Supported commands

The inventory payload codec is now connected to three framed P2P commands:

- `inv`: advertise transaction or block identifiers.
- `getdata`: request the advertised objects.
- `notfound`: report identifiers that the peer cannot provide.

All three commands use the canonical bounded inventory payload defined in [P2P_INVENTORY_V1.md](P2P_INVENTORY_V1.md). The message helpers reject every other command and preserve the inventory codec's type, ordering, duplicate, size, and canonical CompactSize checks.

## Socket helpers

The send helper encodes the inventory payload and sends one framed command over an already-connected blocking socket. The receive helper reads one frame, accepts only the three inventory commands, and decodes into caller-owned bounded storage. On failure, the command and item count are reset.

## Explicit non-goals

These helpers do not implement object lookup, object serving, request scheduling, outstanding-request tracking, per-peer quotas, retry/backoff, not-found policy, transaction or block validation, relay policy, or chain synchronization. An inventory identifier is an untrusted claim, not proof of object availability or validity. Callers must enforce request limits and validate every returned object independently.

## Outstanding request tracking

The companion [P2P_REQUEST_TRACKING_V1.md](P2P_REQUEST_TRACKING_V1.md) module adds a bounded, single-threaded registry for correlating requested inventory items with the peer connection that was asked. It supports exact completion and cleanup on peer disconnect. It does not implement deadlines, retries, peer selection, object parsing, or object validation.
