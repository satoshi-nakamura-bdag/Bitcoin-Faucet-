# BTCF P2P Outstanding Request Tracking V1

## Purpose

The request tracker provides bounded correlation state for object requests sent to peers. It records an opaque connection-scoped 32-byte peer token and one canonical inventory item (transaction or block). A response can complete only an exact peer-and-item pair.

## API behavior

- Capacity is fixed at creation and cannot exceed 50,000 pending entries.
- Duplicate requests for the same item to the same peer are rejected.
- The same item may be outstanding against a different peer.
- Completion removes exactly one matching request.
- Peer teardown can remove all outstanding requests for that connection.
- Invalid item types, zero peer tokens, duplicate entries, and capacity exhaustion are rejected.
- The tracker is single-threaded; callers must serialize access.

## Security and integration boundaries

The peer token is an opaque local connection identifier, not a cryptographic identity or authentication claim. Callers should use a fresh token for each connection lifetime and remove its requests when the connection closes.

This module does not set request deadlines, retry requests, choose peers, impose per-peer quotas, parse object payloads, validate transactions or blocks, or mark objects as accepted. A matching response is only correlated with a prior request. The caller must validate the returned object and apply its own timeout and resource policies before changing chain or mempool state.
