# Proof of Faucet: Engineering Status

Proof of Faucet (PoF) is the proposed block-production and reward-validation model for Bitcoin Faucet. It is not conventional CPU/GPU proof-of-work mining.

## Required protocol properties

- Every block must be validated deterministically by independent nodes.
- A mobile client may submit a claim or eligibility proof, but it must not mint coins or decide consensus.
- Claim identifiers must be replay-protected and bound to the relevant chain, account, and validity window.
- Sybil resistance must not rely on a single easily spoofed device identifier.
- The protocol must define who proposes blocks, how competing proposals are resolved, and how nodes reach finality.
- Reward accounting must be deterministic and bounded by the 21,000,000 BTCF maximum.
- Network time, client clocks, and centralized API responses must not independently authorize issuance.

## Not yet specified

The following are open protocol blockers, not implemented features:

- Validator or block-proposer selection.
- Sybil-resistance assumptions and adversarial threat model.
- Finality and fork-choice rules.
- Claim proof format, privacy model, and verification rules.
- Epoch and halving semantics.
- Network synchronization and state recovery.
- Economic incentives and validator penalties.

A centralized faucet service alone is not a decentralized consensus mechanism. These issues must be resolved before testnet claims can be treated as protocol-valid, and before any Mainnet readiness claim.

## Approved architecture

The project owner has approved the PoF architecture recorded in
[`POF_CONSENSUS_V1.md`](POF_CONSENSUS_V1.md): verifiable eligibility,
verifiable random proposer selection, and BFT checkpoint finality. Paid
participation must not guarantee blocks or rewards and must not purchase
proposer authority or BFT voting power.

This is an architectural approval, not approval of unspecified cryptographic
primitives, numeric thresholds, validator admission rules, emission parameters,
or a claim that consensus is implemented. Those items remain open as described
in the architecture document.
\n\n## Virtual PoF units\n\nThe approved design direction now includes VFH/VFH/s, VFD, and accepted VShares for proposer eligibility/weighting and network-node participation assessment. These are virtual participation accounting units, not physical mining hashes. VFH does not grant BFT voting power. Numeric formulas, event proofs, retargeting, node metrics, and thresholds remain unspecified. The design is documented in [`VIRTUAL_POF_UNITS_V1.md`](VIRTUAL_POF_UNITS_V1.md); no implementation or live dashboard is claimed.\n