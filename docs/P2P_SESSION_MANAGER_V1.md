# P2P Session Manager V1

## Purpose

Coordinates the connected-peer registry and peer-scoped request tracker. This
bounded, single-threaded component does not create sockets or perform handshakes.

## Lifecycle

1. Complete the version and chain/genesis handshake.
2. Add the connection with a fresh nonzero opaque local peer token.
3. Track requests only for registered peers.
4. On disconnect, remove the peer; all its pending requests are cleared.
5. The networking loop may expire timed requests using its monotonic clock.

## Request deadlines

Timed requests use absolute monotonic ticks supplied by the caller. The manager
does not access wall-clock time or create a timer. The caller chooses the tick
unit and timeout policy, invokes expiration regularly, and decides whether and
where to retry expired requests. Expiration never creates a new request.

## Bounds and limitations

Peer capacity is limited to 4096 and pending requests to 50000. The manager is
single-threaded and requires external synchronization if shared across threads.
Peer tokens are local connection identifiers, not authenticated remote identities.

Socket ownership, automatic retry, peer scoring, per-peer quotas, object lookup,
block synchronization, and object validation are not implemented. Advertised
peer height and services are not proof of truthful peer behavior.
