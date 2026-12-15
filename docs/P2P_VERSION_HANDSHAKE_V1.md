# BTCF P2P Version Handshake V1

## Version payload

The initial version payload is exactly 104 bytes, with fixed-width little-endian integers:

| Field | Size |
| --- | ---: |
| Minimum protocol version | 4 |
| Maximum protocol version | 4 |
| Services bit field | 8 |
| Sender timestamp | 8 |
| Sender nonce | 8 |
| Advertised start height | 8 |
| Chain ID | 32 |
| Genesis block hash | 32 |

The decoder rejects truncated or trailing bytes, zero protocol minima, inverted version ranges, zero nonces, and empty chain/genesis identifiers. Timestamp, service bits, and advertised height are informational at this stage and must not independently authorize consensus or trust.

## Negotiation

Peers must present identical chain IDs and genesis hashes. The negotiated version is the highest version in the intersection of their supported ranges. A missing intersection or mismatched chain identity rejects the peer handshake.

## Security boundary and remaining work

The nonce is caller-generated and must be unpredictable and unique per live connection to support later self-connection/replay checks; this codec does not generate it or enforce uniqueness. The codec does not authenticate peers, validate advertised height, define service-bit semantics, perform address exchange, or implement connection lifecycle. The peer-validation helper additionally rejects self-connection nonces, timestamps outside a caller-configured clock-skew window, and replayed nonces through an atomic caller-supplied check-and-record callback. The caller must maintain that nonce cache for the live connection/replay window; this library does not persist it. A socket-level helper now sends the local `version` frame, receives and decodes the remote `version` frame, validates chain/genesis compatibility, negotiated version, timestamp skew, self-connection nonce, and replay nonce before reporting success. It operates on an already-connected blocking socket; socket creation, timeouts, connection lifecycle, authentication, and nonce-cache persistence remain caller responsibilities. Network magic and genesis parameters remain unset until chain parameters are ratified. A successful version exchange is not proof of peer honesty or consensus validity.
