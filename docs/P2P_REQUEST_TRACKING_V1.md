# BTCF P2P Outstanding Request Tracking V1

## Purpose

The bounded request tracker correlates object requests with the connection that
was asked for the object. Only transaction and block inventory items are valid.

## Behavior

- Capacity is fixed at creation and cannot exceed 50,000 entries.
- Duplicate requests for the same item to the same peer are rejected.
- The same item may be outstanding against a different peer.
- Completion removes exactly one matching peer-and-item request.
- Peer removal clears all requests assigned to that connection.
- Timed requests carry an absolute monotonic deadline supplied by the caller.
  They expire when the caller's current monotonic tick is greater than or equal
  to that deadline. The tracker does not read a system clock.
- Untimed requests remain pending until completion or peer removal.
- Expiration removes requests; it does not automatically retry or select another peer.

## Security and integration boundaries

The peer token is an opaque local connection identifier, not a cryptographic
identity. Use a fresh token for each connection lifetime and remove requests
when the connection closes. The tracker is single-threaded; callers serialize
access and must use a consistent monotonic tick source and unit.

A matching response is only correlated with a prior request. The caller must
validate returned objects before changing chain or mempool state. Deadlines,
retries, peer selection, per-peer quotas, object parsing, and consensus
acceptance are separate responsibilities.
