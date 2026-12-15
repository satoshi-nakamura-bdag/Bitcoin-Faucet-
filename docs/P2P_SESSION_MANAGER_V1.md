# P2P Session Manager V1

## Purpose

The session manager coordinates the existing connected-peer registry and
peer-scoped pending-request tracker. It is a bounded, single-threaded lifecycle
component; it does not create sockets, perform handshakes, select peers, or
download/validate blocks and transactions.

## Lifecycle

1. The networking layer completes the version and chain/genesis handshake.
2. The caller adds the connection using a fresh, nonzero opaque local peer token.
3. Requests may be tracked or completed only for currently registered peers.
4. On disconnect, the caller removes the peer. The manager removes all pending
   requests assigned to that peer before removing its registry entry.

The token is connection-scoped and is not a cryptographic remote identity.
Callers must not reuse a token while stale callbacks from its old connection
could still arrive.

## Bounds and limitations

Peer capacity is constrained by the peer-registry limit (4096). Pending request
capacity is constrained by the request-tracker limit (50000). The manager is
single-threaded and requires external synchronization if used across threads.

Request deadlines, retries, per-peer quotas, socket ownership, peer scoring,
object lookup, block synchronization, and object validation are not implemented.
The component does not establish that a peer's advertised height or services
are truthful.
