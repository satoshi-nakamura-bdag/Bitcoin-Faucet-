# Proof of Network Participation: Engineering Status

Proof of Network Participation (PoNP) is the proposed block-production and reward-validation model for Bitcoin Network. It is not conventional CPU/GPU proof-of-work mining.

## Required protocol properties

- Every block must be validated deterministically by independent nodes.
- A mobile client may submit a claim or eligibility proof, but it must not mint coins or decide consensus.
- Claim identifiers must be replay-protected and bound to the relevant chain, account, and validity window.
- Sybil resistance must not rely on a single easily spoofed device identifier.
- The protocol must define who proposes blocks, how competing proposals are resolved, and how nodes reach finality.
- Reward accounting must be deterministic and bounded by the 21,000,000 BTC maximum.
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

The project owner has approved the PoNP architecture recorded in
[`POF_CONSENSUS_V1.md`](POF_CONSENSUS_V1.md): verifiable eligibility,
verifiable random proposer selection, and BFT checkpoint finality. Paid
participation must not guarantee blocks or rewards and must not purchase
proposer authority or BFT voting power.

This is an architectural approval, not approval of unspecified cryptographic
primitives, numeric thresholds, validator admission rules, emission parameters,
or a claim that consensus is implemented. Those items remain open as described
in the architecture document.


## Virtual PoNP units

The approved design direction now includes VFH/VFH/s, VFD, and accepted VShares for proposer eligibility/weighting and network-node participation assessment. These are virtual participation accounting units, not physical mining hashes. VFH does not grant BFT voting power. Numeric formulas, event proofs, retargeting, node metrics, and thresholds remain unspecified. The design is documented in [`VIRTUAL_POF_UNITS_V1.md`](VIRTUAL_POF_UNITS_V1.md); no implementation or live dashboard is claimed.


## Hybrid BFT cryptography status

BFT V1 remains an experimental Ed25519 vote/certificate primitive. It now
supports canonical NIL votes for both PREVOTE and PRECOMMIT: an all-zero block
ID may form a same-target NIL certificate, but the commit gate never finalizes
a NIL target. The separate BTCFBFT2 experimental hybrid module also supports
NIL vote targets while requiring both Ed25519 and ML-DSA-65 signatures; it
verifies same-target certificates against a caller-supplied validator set.
Both signatures are mandatory in V2, and validator membership binds the
validator ID to both public keys. The V2 module has codec and certificate tests,
but it is not a complete BFT state machine and is not activated for any network.
Quorum policy, validator governance, >2/3 weighted quorum arithmetic,
timeouts, view changes, locking, equivocation handling, persistence, and
multi-node safety/liveness tests remain protocol blockers.

## Full-block envelope V1 engineering status

A bounded canonical block-envelope codec is now implemented in
`btcF_block_v1`. It carries the existing 116-byte header, a bounded
transaction count, and length-prefixed canonical V1 transactions. The codec
recomputes transaction IDs and verifies the ordered transaction Merkle root;
it rejects malformed encodings, truncation, trailing bytes, insufficient
caller buffers, and envelopes larger than 4 MiB.

The experimental `btcF_utxo_ledger_apply_block` API applies ordinary
transactions in block order against a deep staged copy of the in-memory
ledger. It replaces the original state only after every transaction succeeds;
a late invalid transaction leaves earlier spends and outputs unapplied.

These are library-level codec and state-transition milestones only. They are
not yet connected to the node's P2P block download/relay path or a persistent
block store. Transaction authorization/script execution, coinbase and reward
validation, PoNP, BFT finality, and consensus-aware chainstate integration
remain unfinished. See
[`BTCN_BLOCK_ENVELOPE_V1.md`](BTCN_BLOCK_ENVELOPE_V1.md) and
[`UTXO_LEDGER_V1.md`](UTXO_LEDGER_V1.md).

## Latest automated validation

Commit `c44e31af` passed all 38 CTest tests and the four-job GCC/Clang
Release and ASan/UBSan CI matrix, including the full-block envelope and atomic
UTXO block-application tests. The direct P2P header-sync integration also
passed on this validated source revision. These are software build/test
results, not a security audit, public-network deployment, or Mainnet readiness
evidence.

The Android APK workflow for this source revision is separate from the C
protocol validation and must be checked independently. No production release
or Mainnet activation is authorized by these results.
