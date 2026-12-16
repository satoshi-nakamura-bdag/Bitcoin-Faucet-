# V-SHA256 Virtual Participation Engine V1

**Status:** Partial implementation. The authenticated PoN event envelope is implemented; V-SHA256 accounting is not implemented and no PoN consensus activation is enabled.  
**Project:** Bitcoin Network (BTC)  
**Parent architecture:** Proof of Network Participation (PoNP)

## 1. Purpose

V-SHA256 is the proposed name for a lightweight virtual participation and rate-control engine used by the Bitcoin Network mobile client and, where specified, independently verifying nodes.

Despite its name, V-SHA256 does **not** execute SHA-256 proof-of-work, does not calculate real hash-rate, and does not prove that a device performed cryptographic work. It is not a replacement implementation of the SHA-256 cryptographic hash function. The name describes a virtual participation model inspired by the familiar difficulty and share-accounting concepts of mining systems.

## 2. Design goals

- Allow ordinary mobile devices to participate without CPU/GPU proof-of-work loops.
- Keep client resource use low and bounded.
- Account for protocol-defined, verifiable participation events rather than self-reported counters.
- Provide a deterministic difficulty/rate controller for qualifying virtual participation events.
- Prevent duplicate event acceptance through chain, epoch, participant, nonce, and replay-window binding.
- Keep proposer eligibility separate from BFT validator voting power.
- Avoid representing virtual activity as cryptographic work or guaranteed income.

## 3. Conceptual components

1. **Participation event collector:** receives signed or otherwise authenticated participation events.
2. **Eligibility verifier:** checks the event against the active PoNP rules. Client assertions alone are insufficient.
3. **Virtual share accountant:** records accepted events and derives virtual participation units from protocol-defined inputs.
4. **Difficulty/rate controller:** adjusts qualification thresholds to target a bounded event-acceptance rate.
5. **Proposer-selection interface:** exposes only the canonical, verified participation state required by the separately specified proposer-selection protocol.
6. **BFT finality layer:** validates and finalizes blocks independently of virtual participation scores.

## 4. Virtual difficulty is not proof-of-work difficulty

A conventional proof-of-work target controls the expected amount of cryptographic computation needed to find a valid hash. V-SHA256 has no such computation and therefore cannot inherit SHA-256's Sybil resistance or work-based security.

Its difficulty parameter is a **participation qualification threshold** or event-rate control. It may be adjusted from a deterministic window of accepted, valid events, but the exact formula, bounds, window, update cadence, and anti-manipulation rules are not yet approved.

A client must never be permitted to set the network difficulty, claim a share by locally changing a counter, or use its own clock as the sole source of event validity.

## 5. Resource and energy claims

The design avoids intentional CPU/GPU mining loops. It cannot truthfully promise zero CPU use, zero energy use, or zero battery impact: the application still performs ordinary computation, cryptographic checks, storage, and network communication. Implementations must measure and document actual resource use and should support pause, throttling, and battery/thermal safeguards.

## 6. Security boundary

V-SHA256 is not a security primitive and does not secure the chain by itself. Network security must come from independently verifiable protocol rules, Sybil-resistance assumptions, secure proposer selection, transaction and block validation, and a correctly specified and implemented BFT protocol.

Virtual participation units must not:
- Grant BFT voting power or validator membership.
- Override validator admission or BFT quorum rules.
- Guarantee block production, rewards, or financial returns.
- Be accepted solely on the basis of a mobile client's report.
- Be treated as real SHA-256 hashes or measured physical hashrate.

## 7. Unresolved parameters

The following remain open and must be specified, tested, and approved before consensus activation:

- Canonical participation event and evidence format.
- Cryptographic authentication and privacy model.
- Sybil-resistance and device-fraud threat model.
- Virtual share unit scale and accounting formula.
- Difficulty/rate-control formula, bounds, windows, and retarget rules.
- Epoch and replay-protection semantics.
- Proposer-selection randomness and bias resistance.
- State persistence, recovery, and cross-node deterministic verification.
- Interaction with reward allocation and the 21,000,000 BTC supply cap.

No numeric values are invented by this document.

## 8. Implementation status

This document records a design direction only. The repository now includes a signed, chain- and epoch-bound PoN event envelope. This authenticates key possession only. Evidence verification, Sybil resistance, VFH/VFD/VShare accounting, rate control, proposer selection and reward integration remain incomplete. V-SHA256 is not active on a testnet or Mainnet.

The project must not advertise V-SHA256 as SHA-256 proof-of-work, a zero-energy miner, a Sybil-proof mechanism, or a completed source of blockchain security.
