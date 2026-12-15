# Proof of Network Participation Consensus Architecture V1

## Status

**Architecture approved; protocol parameters and implementation are not finalized.**

The project owner approved the following architecture for Bitcoin Network (BTC):

1. Verifiable participant eligibility.
2. Verifiable random selection of a block proposer from the eligible set.
3. BFT checkpoint finality.
4. Paid participation tiers must not guarantee block production or rewards and must not purchase proposer authority or BFT voting power.

This document records that architectural decision. It does not claim that PoNP, proposer selection, a randomness beacon, validator networking, or BFT finality is implemented.

## Design goals

- Keep PoNP distinct from conventional CPU/GPU proof-of-work.
- Make eligibility and proposer selection independently verifiable by every fully validating node.
- Ensure clients submit evidence; clients never decide issuance or mutate consensus state.
- Make block validity deterministic across nodes.
- Prevent duplicate claims, replay, and conflicting finalized histories.
- Keep free participation meaningful and prevent payment from buying consensus control.
- Enforce the 21,000,000 BTC maximum supply under deterministic issuance rules.

## Consensus roles

The architecture separates three roles. Their exact admission rules remain protocol parameters.

### Participants

Participants submit eligibility evidence and may be included in the eligible set for a defined epoch. A participant's phone or application is an untrusted evidence-collection and submission client. It is not a trusted issuer and cannot create BTC.

### Block proposers

For each proposal slot, every validating node must derive the same eligible candidate set and verify the same selection proof. A selected proposer may construct and broadcast a candidate block. Selection does not make that block valid: all nodes independently validate its contents and issuance.

The selection algorithm, randomness source, epoch boundaries, eligibility weighting, tie-breaking, and fallback behavior are **UNSET**. A verifiable random function or another publicly verifiable selection primitive may be evaluated, but no primitive is selected by this document.

### BFT validators

Validators vote on candidate block/checkpoint commitments under a BFT protocol. A proposal is not final merely because it was produced by an eligible proposer or received by peers. Finality requires a valid commit certificate under the finalized validator-set and quorum rules.

Validator admission, validator-set changes, voting keys, quorum threshold, timeout/view-change rules, evidence handling, and safety/liveness assumptions remain **UNSET**. These must be specified before implementation is considered consensus-compatible.

## Eligibility and anti-Sybil requirements

The eligibility system must define:

- The evidence a participant must provide.
- How evidence is verified deterministically by independent nodes.
- The scope and lifetime of an eligibility credential.
- Epoch binding, chain binding, expiry, revocation, and replay protection.
- Duplicate and collusive participation handling.
- Privacy boundaries and retention limits for personal data.
- How verification works when external services are unavailable.

A phone number, device identifier, IP address, VPN signal, or single centralized API response is not sufficient on its own to prove one-human-one-account. VPN/proxy detection can be a risk signal, not a guaranteed identity proof. The protocol must document its actual Sybil-resistance assumptions and known limitations.

No client-provided boolean such as `eligible=true` is consensus evidence. Nodes must verify a defined proof or credential against protocol rules.

## Verifiable proposer selection

A future specification must define a deterministic function conceptually equivalent to:

`selection = Select(chain_id, epoch, slot, eligible_set, public_randomness)`

All inputs must be authenticated, canonical, and independently reconstructible by validating nodes. The randomness process must define:

- How randomness is generated and committed.
- How participants can verify it was not selectively withheld or biased.
- How proposer grinding, last-revealer attacks, and selective aborts are mitigated.
- How nodes recover if randomness contributions are missing.
- How the eligible set is frozen for a slot or epoch.
- How selection proofs are encoded and verified.

The exact function, cryptographic primitive, encoding, and fallback are **UNSET**. No placeholder or client-generated random number may be treated as a production selection proof.

## BFT finality and safety

The BFT layer must provide a deterministic finality certificate over a canonical block or checkpoint identifier. Nodes must reject invalid votes, duplicate votes, conflicting votes where prohibited, malformed certificates, and certificates from the wrong validator set or height/round.

The finalized protocol must specify:

- Validator-set commitment and activation height.
- Vote message domains and canonical serialization.
- Height, round, step, block identifier, and chain identifier binding.
- Signature scheme and key rotation/revocation.
- Quorum calculation and commit-certificate verification.
- Equivocation evidence and deterministic handling.
- Timeout, round change, and recovery behavior.
- Network-partition and Byzantine fault assumptions.

Until those rules are complete, the current block-header and P2P frame modules are serialization/transport primitives only; they do not provide consensus or finality.

## Paid and free participation

Paid device entitlements may affect only a separately specified, bounded reward-share calculation if that policy is later ratified. They must not:

- Guarantee a block, payout, or return.
- Increase the network block rate or issuance budget.
- Grant proposer selection rights, validator admission, BFT voting power, or finality control.
- Bypass eligibility, anti-Sybil, replay, or claim-verification rules.

Free participants must retain a real participation path. Paid multipliers, tier prices, caps, reward-share mathematics, and entitlement duration remain subject to separate approval and public disclosure. Payment processing must not be able to mint BTC or unilaterally alter consensus state.

## Issuance and supply

All issuance must be deterministic and validated by every node. The 21,000,000 BTC maximum is a hard upper bound, not permission for a client, faucet server, proposer, or payment processor to mint rewards. The precise faucet reward budget, block reward schedule, epoch accounting, rounding, unclaimed-reward treatment, and fee rules remain **UNSET** pending reconciliation with the approved allocation plan.

## Required implementation sequence

1. Publish a complete threat model and adversary assumptions.
2. Specify eligibility credentials, verification, privacy, expiry, and replay protection.
3. Specify the epoch model and eligible-set commitment.
4. Select and specify the public randomness protocol and proposer-selection proof.
5. Specify validator admission, validator-set transitions, BFT messages, quorum, and finality certificates.
6. Specify deterministic issuance and reward accounting against the supply cap.
7. Implement independent verification APIs and adversarial test vectors.
8. Add multi-node simulation, partition tests, equivocation tests, restart/recovery tests, and fuzzing.
9. Only then begin a public testnet with explicit experimental status.

## Current implementation boundary

The repository currently contains C scaffolding for supply and amount arithmetic, block-header hashing, Merkle trees, transaction primitives, an in-memory UTXO ledger with snapshots, wallet-key/WIF prototypes, bounded device-weight arithmetic, and a P2P frame codec.

These components do **not** implement the approved PoNP architecture. In particular, there is no production eligibility verifier, public randomness protocol, proposer selector, validator set, BFT voting engine, finality certificate verifier, live P2P node, or complete issuance engine.

No Mainnet-readiness claim is permitted until the complete protocol is implemented, independently reviewed, and tested.


## Virtual PoNP participation accounting (approved design direction)

The project owner has approved dedicated virtual PoNP units—VFH, VFH/s, VFD, and accepted VShares—as part of the PoNP design. Verified VFH-derived participation is intended to inform the eligible set/relative proposer-selection weight and the assessment of network-node participation and service contribution. VFD governs the qualification threshold for participation events.

This accounting layer must be deterministic and independently verifiable by every node. It does not represent physical proof-of-work. It does not create additional blocks or guarantee a participant a block or reward. Node participation assessment is distinct from BFT validator authority: VFH alone cannot grant validator membership or voting power, and BFT quorum/finality rules remain separate.

The unit scale, share proof, VFH calculation, VFD adjustment, node metrics, eligibility thresholds, caps, epoch rules, and weighting formula remain UNSET. See [`VIRTUAL_POF_UNITS_V1.md`](VIRTUAL_POF_UNITS_V1.md) for the design boundary and unresolved parameters.
