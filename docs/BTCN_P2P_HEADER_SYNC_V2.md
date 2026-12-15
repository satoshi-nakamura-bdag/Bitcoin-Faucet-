# BTCN P2P Header Synchronization Message V2

Status: protocol codec foundation only; not yet wired into the node transport.

## Request

The `getheaders` command carries exactly 12 payload bytes:
- `start_height`: unsigned 64-bit little-endian height, inclusive.
- `max_headers`: unsigned 32-bit little-endian response limit.

The limit must be between 1 and 2,000. A peer must reject malformed lengths and out-of-range limits. Responses use the existing canonical V1 header-list codec (`headers`), which validates each header and parent linkage within the returned batch.

## Synchronization rules for node integration

- The serving node must read only from its canonical persisted header store.
- The response begins at the requested height and must not exceed the requested count or the P2P frame payload bound.
- The receiving node must compare the first returned header with its known parent before appending any header.
- Headers are not blocks and do not establish transaction validity or BFT finality.
- Do not switch the active chain tip based on headers alone. Chain selection, BFT commit certificates, block retrieval, full block validation, and persistent chainstate remain separate gates.

This message codec does not implement peer scheduling, request timeouts, fork handling, block synchronization, or node integration. No Mainnet/Testnet activation is implied.
