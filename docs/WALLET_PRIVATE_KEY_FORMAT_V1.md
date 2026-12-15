# BTCF Wallet Private Key Format V1

**Status:** Approved wallet direction; network parameters and signing rules remain unresolved.

## 1. User-facing key model

The BTCF wallet uses a raw private key export in Bitcoin-style Wallet Import Format (WIF). A mnemonic or seed phrase is not required and must not be presented as the primary backup method.

WIF is an export/import encoding for a private key. It is not encryption. Anyone who obtains an unencrypted WIF can control the funds associated with that key.

## 2. Cryptographic compatibility

Standard WIF encodes a 32-byte secp256k1 private scalar. The conventional compressed-key form contains:

1. One network/version byte.
2. The 32-byte secp256k1 private scalar.
3. A trailing 0x01 marker indicating compressed public-key serialization.
4. A four-byte checksum: the first four bytes of SHA-256(SHA-256(payload)).
5. Base58 encoding of the payload and checksum.

The uncompressed form omits the trailing 0x01 marker, but BTCF wallet implementations should target compressed public keys only unless a later protocol decision explicitly requires otherwise.

WIF is not compatible with Ed25519 seeds. The current BTCF cryptographic scaffold exposes Ed25519 operations; it must not be reused to parse or derive standard WIF keys. The repository now contains a secp256k1 implementation using OpenSSL for compressed public-key derivation and WIF encoding/decoding with caller-supplied network version bytes. This is a tested low-level primitive, not a complete wallet or a production custody claim.

## 3. Network version bytes

Bitcoin commonly uses 0x80 for mainnet WIF and 0xEF for test-network WIF. BTCF is an independent network, so its version-byte policy must be explicitly selected and tested before wallet interoperability is finalized.

**BTCF Mainnet WIF version: UNSET.**  
**BTCF Testnet WIF version: UNSET.**

Implementations must reject unknown version bytes and must never silently interpret a key for another network as a BTCF key.

## 4. Key generation and custody requirements

- Generate private scalars with a cryptographically secure random-number generator supplied by the platform cryptographic library.
- Validate that the scalar is in the valid secp256k1 range before use.
- Generate and derive keys locally on the user's device.
- Never transmit private keys or WIF strings to a server, telemetry endpoint, repository, support channel, or ChatGPT.
- Never log WIF values.
- Clear temporary secret buffers with a secure cleansing function after use.
- Encrypt locally stored wallet material. The encryption/KDF and Android hardware-backed storage integration require a separate reviewed design; do not invent a weak custom scheme.
- Require explicit user confirmation before displaying or exporting plaintext WIF.
- Warn users that screenshots, clipboard history, backups, malware, and anyone viewing the WIF may expose the funds.
- Do not request, collect, or store a developer's private key. The developer receiving address remains unspecified until the wallet is ready.

## 5. Key signing primitive

The C wallet-key module now includes secp256k1 digest signing and verification using OpenSSL. Signatures are encoded as DER and normalized to low-S; verification rejects non-canonical DER and high-S signatures. These are generic 32-byte digest primitives only. They do not define a BTCF transaction sighash, script interpreter, address format, or complete transaction authorization protocol. Do not treat them as a production transaction-signing implementation until those protocol rules are specified and tested.

## 5. Import and export validation

The existing decoder validates Base58 characters, checksum, caller-supplied expected network version, compressed-key marker, exact payload length, and secp256k1 scalar range. A complete wallet integration must also derive and validate the compressed public key before accepting the imported key. A WIF decoder must:
- Decode Base58 while rejecting invalid characters and non-canonical encodings.
- Verify the four-byte double-SHA-256 checksum in constant time where applicable.
- Verify the BTCF network version.
- Require the compressed-key marker for the initial wallet profile.
- Require exactly 32 secret bytes and validate the secp256k1 scalar range.
- Derive the public key locally and verify that it is a valid compressed secp256k1 point.
- Reject malformed, wrong-network, out-of-range, or unsupported encodings without partial wallet creation.

An exporter must produce the canonical compressed WIF for the selected BTCF network version.

## 6. Encrypted keystore primitive

The C wallet-key module includes a version-1 encrypted keystore container using scrypt (N=32768, r=8, p=1) to derive an AES-256 key and AES-256-GCM for authenticated encryption. The binary container stores a magic value, format version, random salt, random nonce, 32-byte ciphertext, and 16-byte authentication tag. The implementation rejects incorrect passphrases or modified ciphertext and clears derived key buffers. The C module now also provides encrypted keystore file save/load helpers. Saving encrypts the key first, writes a same-directory temporary file with owner-only permissions, fsyncs it, and atomically links it into place without replacing an existing wallet file. Loading rejects non-regular files, unexpected file sizes, and (where supported) symbolic links, then authenticates/decrypts the container and clears the output buffer on failure. This is a POSIX file-lifecycle primitive, not a full wallet manager: Android Keystore integration, biometric/user-presence policy, backup/restore UX, secure deletion, directory-fsync guarantees, and independent security review remain outstanding. The wallet-manager API also supports passphrase rotation: it first decrypts with the current passphrase, encrypts the same key under a new passphrase, writes a mode-0600 same-directory temporary file, fsyncs it, and atomically renames it over the existing keystore. A failed validation or write leaves the prior keystore in place; directory-fsync durability and concurrent multi-process wallet access are not guaranteed. Users must not treat an unreviewed application wrapper as production-ready custody software.

## 6. Address and signature dependencies

WIF alone does not define BTCF addresses, transaction scripts, or transaction signatures. The following must be specified together before a production wallet is implemented:
- secp256k1 public-key derivation and compressed-key encoding;
- BTCF address format and network prefixes;
- transaction authorization/script rules and signature hash domain;
- signature algorithm and canonical encoding;
- wallet encryption, backup, recovery, and secure deletion behavior.

The existing Ed25519 crypto module is a separate prototype and is not compatible with this WIF profile. Do not mix Ed25519 public keys with WIF-derived secp256k1 keys.

## 7. Address encoding prototype

The wallet-key module includes a parameterized Base58Check P2PKH-style address encoder/decoder for compressed secp256k1 public keys. It uses HASH160 (SHA-256 followed by RIPEMD-160), a caller-supplied one-byte network version, and a four-byte double-SHA-256 checksum. A known public-key/address vector is included in tests. BTCF Mainnet and Testnet address version bytes remain UNSET; this prototype does not establish a final BTCF locking-script or transaction authorization standard. Do not publish addresses generated with an arbitrary test version as BTCF Mainnet addresses.

## 7. Post-quantum migration

WIF is a classical secp256k1 key encoding and does not provide post-quantum security. The repository now contains an experimental secp256k1/WIF + ML-DSA-65 authorization envelope requiring both signatures. It is not a transaction wire format or activated spend rule. The matching ML-DSA keypair is not yet integrated into the wallet's persistent encrypted file, address/script format, backup/recovery workflow, or Android hardware-backed storage. Do not claim that WIF or secp256k1 is quantum-resistant.

## 8. Implementation status

Implemented in the C scaffold: secp256k1 private-key generation, compressed public-key derivation, WIF encode/decode with caller-supplied version, DER low-S digest signing/verification, parameterized Base58Check P2PKH-style address encode/decode, and an scrypt/AES-256-GCM encrypted-keystore primitive. The wallet-manager layer composes these primitives to create an encrypted wallet file, import a WIF key, derive an address from an encrypted wallet, and explicitly export WIF when requested; network version bytes remain caller-supplied. Tests cover these primitives. Not implemented: persistent encrypted storage of the ML-DSA keypair alongside the WIF key, a complete wallet UI, Android Keystore/biometric integration, BTCF network version bytes, finalized address/locking-script rules, transaction sighash/script verification, transaction construction/broadcast, backup/restore workflow, secure deletion, or independent audit. The developer receiving address remains intentionally unset until the wallet is ready. No generated private key or WIF is to be sent to the project maintainer or stored in the repository.
