# Post-Quantum Security Roadmap

Post-quantum cryptography (PQC) is a core design objective for BTCF. Primitive wrappers for ML-DSA-65 and ML-KEM-768, an experimental secp256k1/WIF + ML-DSA-65 wallet authorization envelope, and an experimental Ed25519 + ML-DSA-65 BFT V2 vote/certificate primitive are now present. These prototypes are not activated network rules and do not make BTCF Mainnet-ready or quantum-resistant.

## Design requirements

- Maintain cryptographic algorithm agility in key, signature, address, and protocol encodings.
- Evaluate standardized post-quantum signature schemes such as ML-DSA for transaction authorization.
- Evaluate post-quantum mechanisms for key establishment and secure transport.
- Define a hybrid classical-plus-post-quantum migration path with explicit downgrade resistance.
- Consider validator and block-signing requirements separately from wallet signatures.
- Specify key rotation, recovery, address versioning, and migration of existing funds.
- Document security assumptions, implementation dependencies, and cryptographic review results.

## Implementation gates

1. Select standards and reviewed implementations; pin dependencies and versions.
2. Specify canonical encodings and domain separation.
3. Add positive, negative, malformed-input, and cross-version test vectors.
4. Benchmark mobile and node performance without weakening security parameters.
5. Conduct independent cryptographic and protocol audits.
6. Enable algorithms only through an explicit, consensus-compatible activation plan.

BTCF must not be described as quantum-resistant until the relevant components are implemented, independently reviewed, and activated safely.


## Current implementation snapshot

- ML-DSA-65 and ML-KEM-768 OpenSSL EVP wrappers: implemented, provider-dependent.
- Wallet hybrid signature envelope: experimental secp256k1/WIF + ML-DSA-65; not yet persisted in the wallet file or used by transaction consensus.
- BFT hybrid vote V2: experimental Ed25519 + ML-DSA-65 encoding and same-target certificate verification; not a complete BFT state machine and not activated.
- Encrypted PQ key bundle, wallet-manager integration, PQ address/script rules, and P2P hybrid key establishment: pending.
- Latest verified code CI at commit `c0a10f7`: 28/28 tests passed across GCC/Clang release and sanitizer jobs. This is not an independent audit or Android validation.
