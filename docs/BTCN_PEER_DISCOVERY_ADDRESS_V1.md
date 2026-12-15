# BTCN Peer Discovery Address Codec V1

Status: codec and unit tests implemented; socket-level discovery is not yet active.

## Address payload

The V1 `addr` payload is bounded to 256 entries and uses a 4-byte little-endian entry count followed by fixed 30-byte records:

| Offset | Size | Field |
|---:|---:|---|
| 0 | 4 | Unix timestamp (uint32, little-endian) |
| 4 | 8 | Service flags (uint64, little-endian) |
| 12 | 16 | IP address bytes |
| 28 | 2 | TCP port (uint16, little-endian) |

IPv4 addresses use the IPv4-mapped IPv6 representation. Port zero and the all-zero IP address are rejected. Decoding requires an exact payload length, a caller-supplied output capacity, and a caller-supplied maximum future timestamp skew.

## Security boundaries

An advertised address is untrusted input. It is not proof that a node is reachable, honest, on the correct chain, or authorized to validate blocks. Every connection must still pass the existing BTCN version, chain-ID, genesis-hash, nonce, and verack handshake. Implementations must apply connection limits, duplicate suppression, timeouts, and peer scoring before dialing advertised addresses.

The codec alone does not implement `getaddr`/`addr` socket dispatch, peer persistence, address gossip, DNS seeds, chain synchronization, or Mainnet bootstrap. Those remain separate integration tasks. No Mainnet network magic, chain ID, genesis hash, or public seed endpoint is defined by this change.
