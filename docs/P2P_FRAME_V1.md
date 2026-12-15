# BTCF P2P Frame V1

## Scope

This module implements bounded message framing only. It does not open sockets, discover peers, negotiate protocol versions, validate blocks, or establish consensus.

## Frame layout

| Offset | Size | Field |
| ---: | ---: | --- |
| 0 | 4 | Caller-supplied network magic |
| 4 | 12 | ASCII command, lowercase letters/digits/underscore, NUL padded |
| 16 | 4 | Payload length, unsigned little-endian |
| 20 | 4 | First four bytes of double-SHA-256(payload) |
| 24 | variable | Payload bytes |

The maximum payload is 4 MiB. The decoder requires exactly one complete frame, rejects unknown network magic, invalid command bytes, excess payload, truncated/trailing data, and checksum mismatch. The decoded payload is a borrowed view into the caller's frame buffer.

## Unset protocol parameters

BTCF Mainnet and Testnet magic values remain unset. This API requires the caller to supply the expected magic and does not define or imply official network identifiers.

Protocol version payload encoding and version/chain negotiation are specified separately in [`P2P_VERSION_HANDSHAKE_V1.md`](P2P_VERSION_HANDSHAKE_V1.md). This is a codec and negotiation primitive only; it does not establish an authenticated peer session.

## Remaining network work

Peer sockets, connection lifecycle, handshake/version negotiation, peer identity and bans, rate limits, inventory message transport, object serving, block and transaction relay, sync state machine, eclipse resistance, and adversarial network testing remain unimplemented. Framing success is not evidence of a working decentralized network.

## POSIX stream transport scaffold

The C module also provides blocking send/receive helpers for an already-connected POSIX stream socket. They encode/decode one bounded frame, handle partial reads and writes, retry interrupted system calls, enforce the caller-provided frame-buffer capacity, and validate the network magic and payload checksum. The receive helper validates command syntax and canonical NUL padding immediately after reading the fixed header, before waiting for payload bytes. On receive failure, output command/payload fields are reset to empty values. A local socket-pair test exercises the transport path.

The transport layer now also has a nonce-bound ping/pong helper: it sends an eight-byte little-endian nonce in `ping`, waits for `pong`, and accepts the response only when the nonce matches exactly. This provides a basic keepalive round-trip check, not authentication or a timeout policy; the caller must configure socket timeouts and decide how to penalize or disconnect an unresponsive peer. A socket-pair test covers matching and mismatched pong nonces.

This is not peer discovery or a complete P2P network. DNS/address management, outbound connection policy, listening/accept loops, handshake/version negotiation, peer identity/authentication, protocol message semantics, synchronization, relay policy, rate limits, timeouts, bans, eclipse resistance, and network magic values remain unimplemented or unset. The caller is responsible for socket lifecycle and nonblocking/event-loop integration.

## Inventory command transport

The companion `P2P_INVENTORY_MESSAGES_V1.md` module now binds the canonical inventory payload to `inv`, `getdata`, and `notfound` frame commands. Its socket helpers send or receive one bounded inventory message over an already-connected blocking socket. This is message transport only: object lookup/serving, outstanding-request tracking, quotas, validation, retry policy, and synchronization remain unimplemented.
