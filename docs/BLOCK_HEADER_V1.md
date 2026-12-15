# BTCF Block Header V1

**Status:** Initial implementation milestone; not a complete consensus specification.

## Canonical encoding

The V1 block header is exactly 116 bytes. All integer fields are unsigned and encoded little-endian. Byte arrays are copied in the order shown.

| Field | Width | Offset |
| --- | ---: | ---: |
| Version | 4 bytes | 0 |
| Height | 8 bytes | 4 |
| Timestamp | 8 bytes | 12 |
| Previous block hash | 32 bytes | 20 |
| Transaction Merkle root | 32 bytes | 52 |
| PoF commitment | 32 bytes | 84 |
| **Total** | **116 bytes** | |

The supported header version is 1. The timestamp must be non-zero. A height-zero genesis header must have an all-zero previous-block hash. A non-genesis header must have a non-zero previous-block hash.

## Header identifier

The block header identifier is:

`SHA256(SHA256(serialized_header))`

The implementation uses OpenSSL EVP SHA-256 and hashes the exact 116-byte canonical serialization.

## Scope and limitations

This module implements deterministic header serialization, basic structural invariants, header hashing, direct-parent linkage verification (height increment plus parent-header hash), and verification that an ordered transaction-ID list matches the header's Merkle commitment. These helpers do not execute or authorize transactions, validate PoF evidence, enforce timestamp drift rules, select a chain, resolve forks, persist chainstate, or provide finality.

The PoF commitment is an opaque 32-byte field at this stage. Its construction and validation rules remain unresolved. Genesis timestamp and genesis header values must be fixed in a separate chain-parameters specification before a network can launch.

Do not treat this module as a complete block or consensus implementation.
