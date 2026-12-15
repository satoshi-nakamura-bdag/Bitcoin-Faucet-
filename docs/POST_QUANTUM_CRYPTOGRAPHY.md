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
- A versioned hybrid signature envelope requiring both Ed25519 and ML-DSA-65 signatures, with domain separation and strict rejection of classical-only/downgraded envelopes.
- Hybrid envelope tests for valid verification, altered-message rejection, and algorithm-ID downgrade rejection.
- A self-test that performs key generation, signature verification, and altered-message rejection when the active OpenSSL provider supports ML-DSA-65.
- OpenSSL's built-in ML-DSA and ML-KEM providers require OpenSSL 3.5 or newer. On older OpenSSL/provider builds, capability probes report unavailable instead of pretending that PQ protection is active.

The implementation is an isolated cryptographic primitive. The experimental hybrid envelope currently pairs Ed25519 with ML-DSA-65, matching the existing BFT prototype's classical signature family; it is not yet wired into BFT votes or consensus serialization. It is also not a wallet signature format: the wallet's selected WIF key is secp256k1, which requires a separately specified secp256k1 + ML-DSA hybrid spend format. No PQ address derivation, transaction authorization, or P2P handshake integration is active.

## Algorithm choices under implementation

| Purpose | Candidate | Status |
| --- | --- | --- |
| Digital signatures | ML-DSA-65 (FIPS 204) | Primitive wrapper implemented; provider-dependent; integration pending |
| Key encapsulation | ML-KEM-768 (FIPS 203) | Primitive wrapper implemented; provider-dependent; integration pending |
| Transition | Ed25519 + ML-DSA-65 hybrid envelope | Experimental primitive implemented; not integrated into consensus or wallet formats |
| Legacy wallet compatibility | secp256k1/WIF | Existing prototype; not quantum-resistant |

## Verified CI status

The GitHub Actions run for commit `d1c5284` completed successfully with GCC release, Clang release, GCC AddressSanitizer/UndefinedBehaviorSanitizer, and Clang AddressSanitizer/UndefinedBehaviorSanitizer jobs. The test suite reported 26/26 passing. The runner used OpenSSL 3.5.5, which provides the ML-DSA and ML-KEM provider implementations. This verifies the repository's current test suite on that CI environment; it is not an independent cryptographic audit or Android device validation.

## Required next stages

1. Validate ML-KEM-768 against independent FIPS 203 test vectors and another implementation.
2. Define canonical versioned key and signature encodings, algorithm identifiers, and domain separation.
3. Review the experimental hybrid envelope and define its normative use, key identities, canonical wire encoding, and network activation rules.
4. Add wallet key generation/import/export and encrypted-keystore support for PQ key material.
5. Define transaction authorization and address/script versioning for classical, PQ, and hybrid spends.
6. Integrate PQ/hybrid validator signatures into the BFT protocol without conflating validator identity with wallet identity.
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
