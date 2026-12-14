# Post-Quantum Security Roadmap

Post-quantum cryptography (PQC) is a core design objective for BTCF. This document records requirements; it does not claim that PQC has already been implemented.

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
