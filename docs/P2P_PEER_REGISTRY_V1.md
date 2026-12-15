# BTCF P2P Connected Peer Registry V1

## Purpose

The bounded peer registry records connections only after the caller has completed a successful version/chain/genesis handshake. It stores a local opaque connection token and the negotiated protocol version, advertised service bits, and peer start height.

## Lifecycle

- Create a registry with a fixed capacity from 1 to 4,096.
- After `btcF_p2p_handshake_fd` succeeds, the networking layer may add that connection using a fresh nonzero 32-byte local token.
- Duplicate tokens and zero negotiated versions are rejected.
- A disconnect must remove the peer entry and should also call `btcF_p2p_request_remove_peer` with the same token to clear its outstanding requests.
- Metadata lookup succeeds only for currently registered tokens.

## Security and scope

The token is connection-scoped local bookkeeping, not a remote public key, authenticated node identity, reputation, or Sybil-resistant identity. The registry does not open sockets, perform handshakes, enforce connection limits beyond its own fixed capacity, maintain timestamps, choose peers, authenticate service claims, or implement thread safety. The caller must serialize access and must not register a peer before handshake validation succeeds.
