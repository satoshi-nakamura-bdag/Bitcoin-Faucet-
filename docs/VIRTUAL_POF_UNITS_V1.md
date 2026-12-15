# Virtual Proof of Network Participation Units V1

## Status

**Approved design direction; normative formulas and protocol parameters remain UNSET.**

The project owner approved introducing dedicated virtual participation units for Proof of Network Participation (PoNP), with the units used by the protocol design for both block-production eligibility and network-node participation. These units are not conventional proof-of-work hashes and do not represent measured CPU/GPU hash operations.

Provisional terminology:
- **VFH** — Virtual Faucet Hash unit.
- **VFH/s** — Virtual Hashrate, a normalized rate of verified PoNP participation.
- **VFD** — Virtual Faucet Difficulty, the protocol-controlled difficulty/threshold for qualifying participation events.
- **VShare** — a discrete participation share accepted after deterministic verification.

These names are approved for the design. Exact unit scale, formulas, thresholds, retargeting windows, caps, and encodings are not yet approved.

## 1. Purpose

VFH/VFD provide a common, auditable accounting model for participation. They are intended to support:
1. Relative eligibility and verifiable selection of block proposers under the approved PoNP architecture.
2. Measurement of network-node participation and service contribution.
3. Mining-pool-style user statistics in future clients, without implying conventional mining.
4. A common basis for deterministic, independently reproducible participation records.

The user interface may display VFH/s, VFD, accepted VShares, participation history, and probabilistic reward estimates. UI values must be derived from protocol-verifiable records and must never be authoritative merely because a client or centralized API displays them.

## 2. Conceptual flow

1. A participant or node submits a protocol-defined participation event or evidence.
2. Independent nodes validate the evidence, including chain/epoch binding, freshness, replay protection, and eligibility.
3. The protocol evaluates the event against the active VFD rules.
4. Valid events produce canonical VShare records and update the participant's VFH accounting state.
5. The protocol commits the resulting state or its authenticated commitment.
6. The eligible participant set and its weights are used by the separately specified verifiable proposer-selection procedure.
7. A selected proposer creates a candidate block; all nodes validate it, and BFT finality remains a separate confirmation step.

No client may mint VFH, VShares, BTC, or proposer eligibility by changing local counters. Nodes must reconstruct or verify all consensus-relevant state from authenticated protocol data.

## 3. Block-production role

VFH-derived participation weight may influence a participant's relative chance of being included in or selected from the eligible proposer set, subject to the final selection algorithm and anti-manipulation rules.

This does not mean:
- Each account creates its own independent block.
- Higher VFH changes the network's target block interval or creates extra blocks.
- A VFH balance guarantees a block, reward, or fixed reward time.
- Paid entitlements can bypass evidence verification or purchase proposer authority.
- A mobile application can decide proposer selection.

The network-wide block schedule and proposer-selection protocol remain authoritative. Any reward estimate shown to a participant must be explicitly probabilistic and must disclose its assumptions.

## 4. Network-node role

VFH-based records may be used to assess a node's verified participation and operational contribution, such as protocol-defined availability, valid message handling, relay participation, or other measurable services selected by a future specification.

Node evaluation must distinguish:
- **Participation score:** verified contribution under the VFH accounting model.
- **Node eligibility:** whether a node meets the requirements for a particular network role.
- **Validator authority:** membership and voting rights under the separately specified BFT validator-set rules.

VFH may inform node eligibility or service-role qualification only through explicit, deterministic rules. VFH alone does not grant BFT voting power, override validator-set admission, or weaken the BFT safety threshold. A node must not be able to manufacture contribution through self-reported uptime, duplicated messages, Sybil identities, or circular attestations.

## 5. Difficulty and rate control

VFD is intended to regulate the qualification threshold for participation events and help keep accepted-share production within a protocol-defined operating range. It is not Bitcoin mining difficulty and does not measure the amount of cryptographic work performed by physical hardware.

A future normative specification must define:
- The exact event being evaluated and its proof format.
- How VFH/s is derived from accepted, non-duplicated events.
- Whether VFD is global, role-specific, epoch-specific, or has more than one scope.
- Retargeting window, target share rate, adjustment bounds, and rounding.
- Minimum/maximum difficulty and rate limits.
- Epoch transitions and deterministic state snapshots.
- Handling of delayed, reordered, censored, invalid, or conflicting evidence.
- Sybil resistance, identity privacy, collusion resistance, and anti-replay.
- Node restart, state recovery, and historical verification.

Until these are defined, no numeric VFH/s or VFD value is a protocol constant.

## 6. Paid and free participation

Free participation must remain meaningful. If paid virtual-device entitlements are later used, they may affect only a disclosed, bounded participation factor if separately approved and implemented. Payment must not create synthetic verified events, bypass VFD, guarantee rewards, alter block cadence, or grant BFT voting rights.

The protocol must make paid and free contributions independently auditable and protect against multiplying one underlying event across accounts or devices.

## 7. Security requirements

- Consensus-relevant calculations use deterministic integer/fixed-point arithmetic; no floating-point consensus math.
- Inputs are domain-separated and bound to chain ID, protocol version, participant/node identity, epoch, and applicable role.
- Accepted events are unique and replay-protected.
- All counters and accumulators have explicit overflow limits.
- Nodes independently verify event validity and resulting state transitions.
- Retargeting must resist manipulation, selective withholding, burst attacks, and validator/proposer collusion.
- No trusted client clock or single API response may authorize participation weight.
- Privacy-sensitive identity/device evidence must not be unnecessarily published on-chain.
- Consensus and BFT validator authority remain distinct from participation scoring.

## 8. Unresolved protocol parameters

The following remain **UNSET** and must not be silently guessed:
- VFH unit scale and canonical numeric representation.
- VFH/s calculation and accumulation/decay policy.
- VFD formula, scope, initial value, and adjustment bounds.
- VShare proof format and verification rules.
- Global and per-role participation caps.
- Epoch and snapshot timing.
- Eligible-set construction and weighting function.
- Node service metrics and role-specific thresholds.
- Relationship, if any, between VFH and reward-share accounting.
- Paid entitlement multipliers, caps, and duration.
- Sybil-resistance and privacy mechanism.
- Consensus serialization, state commitment, and activation version.

## 9. Implementation boundary

This document records an approved design direction only. It does not claim that VFH, VFD, VShare validation, node scoring, proposer weighting, or a live mining-style dashboard has been implemented. The existing device-weight and proposer-selection code are preliminary scaffolding and must not be treated as a complete implementation of this specification.

Implementation must follow a normative formula specification, deterministic test vectors, adversarial tests, multi-node simulation, and independent security review.


## 10. Free-device daily attribution limit (approved product rule)

The free participation device is limited to at most one successfully
attributed block per account in each rolling 24-hour period. The cooldown must
be derived from canonical network/consensus state and independently enforced
by validating nodes; a participant's device clock or a centralized API
response is not authoritative.

This is a cap on free-device block attribution, not a promise of one block or
one reward per day. The network-wide block schedule, verifiable proposer
selection, independent block validation, and BFT finality remain controlling.
The account credential, privacy-preserving Sybil controls, and exact canonical
time/height representation for the cooldown remain to be specified before
consensus activation. The rule does not yet have an active consensus
implementation.
