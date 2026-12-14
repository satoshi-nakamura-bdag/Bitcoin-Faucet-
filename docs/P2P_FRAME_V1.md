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

## Remaining network work

Peer sockets, connection lifecycle, handshake/version negotiation, peer identity and bans, rate limits, inventory/getdata, block and transaction relay, sync state machine, eclipse resistance, and adversarial network testing remain unimplemented. Framing success is not evidence of a working decentralized network.
