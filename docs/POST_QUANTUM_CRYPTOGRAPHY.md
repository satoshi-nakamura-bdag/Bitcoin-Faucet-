# BTCF Post-Quantum Cryptography

**Status:** Active implementation; not Mainnet-ready and not yet independently audited.

## Security goals

BTCF must support cryptographic agility across wallet keys, transaction authorization, validator signatures, peer communication, and key establishment. A post-quantum migration must prevent downgrade attacks and must not silently reinterpret legacy signatures.

## Implemented code in this milestone

- Provider-backed ML-DSA-65 capability detection through OpenSSL EVP.
- ML-DSA-65 key-pair generation with DER-encoded private/public key output.
- ML-DSA-65 message signing and verification using DER-encoded keys.
- Provider-backed ML-KEM-768 key generation, encapsulation, and decapsulation.
- ML-KEM shared-secret agreement self-test, including secret-buffer clearing on failed operations.
- A versioned Ed25519 + ML-DSA-65 hybrid signature envelope with strict two-signature verification.
- An experimental secp256k1/WIF + ML-DSA-65 wallet authorization envelope. It is not yet a transaction wire format, address/script rule, or Mainnet spend rule.
- An experimental BTCFBFT2 vote codec and same-target certificate verifier requiring Ed25519 AND ML-DSA-65 signatures, with validator membership bound to both public keys.
- Hybrid envelope tests for valid verification, altered-message rejection, and algorithm-ID downgrade rejection.
- A self-test that performs key generation, signature verification, and altered-message rejection when the active OpenSSL provider supports ML-DSA-65.
- OpenSSL's built-in ML-DSA and ML-KEM providers require OpenSSL 3.5 or newer. On older OpenSSL/provider builds, capability probes report unavailable instead of pretending that PQ protection is active.

The wallet and BFT now have separate experimental hybrid authorization primitives. Wallet authorization pairs secp256k1/WIF with ML-DSA-65; BFT V2 pairs Ed25519 with ML-DSA-65 and uses a distinct BTCFBFT2 wire format. Neither is activated as a transaction consensus rule or a complete BFT state machine. PQ keys are not yet integrated into the encrypted wallet keystore, addresses/scripts, transaction format, or authenticated P2P session establishment.

## Algorithm choices under implementation

| Purpose | Candidate | Status |
| --- | --- | --- |
| Digital signatures | ML-DSA-65 (FIPS 204) | Primitive wrapper implemented; provider-dependent; integration pending |
| Key encapsulation | ML-KEM-768 (FIPS 203) | Primitive wrapper implemented; provider-dependent; integration pending |
| Wallet transition | secp256k1/WIF + ML-DSA-65 | Experimental authorization envelope; keystore and transaction integration pending |\n| BFT transition | Ed25519 + ML-DSA-65 | Experimental BTCFBFT2 vote/certificate primitive; not activated as consensus |
| Legacy wallet compatibility | secp256k1/WIF | Existing prototype; not quantum-resistant |

## Verified CI status

The GitHub Actions run for commit `c0a10f7` completed successfully in all four jobs: GCC release, Clang release, GCC AddressSanitizer/UndefinedBehaviorSanitizer, and Clang AddressSanitizer/UndefinedBehaviorSanitizer. The test suite reported 28/28 passing, including wallet hybrid authorization and BTCFBFT2 vote/certificate tests. The runner used OpenSSL 3.5.5. This verifies the CI test suite on that environment; it is not an independent cryptographic audit, independent FIPS vector validation, or Android device validation.

## Required next stages

1. Validate ML-KEM-768 against independent FIPS 203 test vectors and another implementation.
2. Define canonical versioned key and signature encodings, algorithm identifiers, and domain separation.
3. Independently review the experimental wallet and BFT hybrid envelopes, key identities, canonical encodings, and network activation rules.
4. Add wallet key generation/import/export and encrypted-keystore support for PQ key material.
5. Define transaction authorization and address/script versioning for classical, PQ, and hybrid spends.
6. Complete and independently review the BFT V2 state machine around the experimental hybrid vote/certificate primitive, without conflating validator identity with wallet identity.
7. Add authenticated P2P key establishment and session-key derivation using ML-KEM with a reviewed hybrid combiner.
8. Define migration/rotation, recovery, key revocation, and long-term archival verification.
9. Add official test vectors, cross-implementation interoperability tests, fuzzing, performance benchmarks on Android, and independent cryptographic review.
10. Activate only through an explicit network upgrade with version negotiation, activation height/epoch, and strict downgrade protection.

## Safety constraints

- Do not claim that BTCF is quantum-resistant until all consensus-critical and wallet-critical paths are migrated and reviewed.
- Do not invent a custom post-quantum algorithm or hybrid combiner.
- Do not embed private keys in source, logs, command-line arguments, or server requests.
- Do not activate an algorithm merely because it is available in a local OpenSSL provider; all nodes must agree on exact standardized encodings and verification rules.
- Existing Ed25519 and secp256k1 code remains classical and is not made quantum-safe by adding an ML-DSA library wrapper.
