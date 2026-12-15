# BTC Paid Participation Devices

## Approved product direction

Bitcoin Network supports an optional catalogue of virtual participation devices.
Users may purchase device entitlements with **BTC** or **USDT** only after the
payment networks, custody, confirmation, refund, and entitlement-verification
rules have been finalized and reviewed.

An active, verified paid-device entitlement may increase a participant's
bounded virtual participation weight. It does not purchase BTC, a guaranteed
return, a guaranteed reward, a guaranteed block, or a right to create blocks.

## Free device policy

Every account may use one free participation device. The free device is
limited to **at most one successfully attributed block in each rolling
24-hour period per account**. The 24-hour interval is measured by canonical
network/consensus time and accepted chain state, never by the phone's local
clock. The cooldown is enforced by validating nodes and is replay-protected.

This is an eligibility/attribution limit, not a promise that the account will
produce a block every 24 hours. Block production remains subject to the
network-wide schedule, verifiable proposer selection, block validation, and
BFT finality. The free device cannot create an extra block or bypass consensus.
The exact canonical timestamp/height rule and account anti-Sybil credential
remain protocol parameters to be specified before activation.

## Paid device profiles and virtual power

The application may present several paid device models with different
published virtual participation power levels, visually inspired by real
ASIC/mining hardware. Each model must clearly distinguish its **virtual
VFH/s or participation weight** from physical SHA-256 hashrate. The UI may
show a real-hardware-style comparison as an explicitly illustrative display,
but must not claim the phone or virtual device performs the displayed number
of SHA-256 hashes per second.

Paid-device power may affect only a bounded, deterministic PoNP participation
weight or reward-share calculation after that formula is approved and
implemented. It must not grant BFT voting power, validator status, proposer
authority, guaranteed blocks, or guaranteed rewards. Purchasing a device must
not create synthetic verified events or bypass eligibility, replay protection,
or anti-Sybil controls.

## Consensus boundaries

- The target block interval is 5 minutes (an average target of 288 blocks/day).
- Free-device cooldown does not alter the network-wide block interval.
- Paid devices do not increase the network block rate or create extra blocks.
- Paid devices do not grant validator status, proposer authority, voting power,
  finality control, or permission to mint.
- All reward budgets remain subject to the 21,000,000 BTC supply cap and the
  consensus-defined network participation emission budget.
- The mobile app is an interface. It cannot self-issue entitlements or rewards.
- Paid and free participants must use the same claim validation, replay
  protection, identity/eligibility checks, and anti-abuse rules.

## Initial weight policy proposal

The C scaffold exposes a deterministic multiplier in basis points:
- 10,000 BPS = 1.00x baseline participation weight.
- 15,000 BPS = 1.50x illustrative multiplier.
- 20,000 BPS = 2.00x hard ceiling in the current prototype.

The 2.00x ceiling is a provisional engineering limit and is not yet a final
economic promise. Higher catalogue tiers, including any proposed 5x, 10x, or
20x weights, are not approved or implemented. Device catalogue tiers, prices,
entitlement duration, per-account limits, renewal rules, refund handling, and
final multipliers must be published and ratified before any sale or consensus
activation. The free-device 24-hour rule does not approve any paid-device
multiplier or price.

The multiplier affects only the participant's weight in a future deterministic
reward-share calculation. It does not increase the total reward budget. The
exact share formula, rounding, treatment of inactive devices, and epoch
accounting remain protocol specification work.

## Payments and entitlement verification

BTC and USDT are the approved payment options. The exact USDT network(s),
confirmation thresholds, BTC confirmation policy, payment address custody,
underpayment/overpayment handling, refunds, and treasury controls are not yet
selected. Do not accept production payments until these are specified.

A payment processor or backend may observe deposits, but a single backend must
not be able to mint BTC or unilaterally alter consensus state. Entitlements
must be represented by verifiable, replay-protected records with explicit
activation and expiry. Payment secrets and wallet private keys must never be
embedded in the mobile application.

## Abuse resistance and fairness

Before launch, specify and test:
- Sybil resistance that does not rely only on a spoofable device identifier.
- How one account is bound to one free-device cooldown without exposing
  unnecessary personal information.
- Per-account and per-epoch weight caps.
- Device transfer, account recovery, expiration, and revocation semantics.
- Duplicate payment detection and chain-reorganization handling.
- Rate limits and detection of automated or collusive claims.
- A transparent free-participation path and public disclosure of paid-weight
  effects.

## Implementation status

The current C module only validates and calculates a bounded effective
participation weight. It does not process payments, issue entitlements, select
block proposers, validate claims, distribute rewards, or implement consensus.
The free-device 24-hour policy is an approved product rule in this document,
not yet an enforced consensus rule. Those features remain unimplemented and
must not be advertised as operational.

## Signed entitlement verifier scaffold

The C core includes a canonical, domain-separated Ed25519 signature
verification primitive for device entitlement records. Its signed payload
binds the chain ID, unique entitlement ID, participant ID, product ID, payment
reference, activation epoch, expiry epoch, revocation version, and multiplier.
Integer fields use fixed-width little-endian encoding.

The verifier rejects empty identifiers, invalid epoch ranges, multipliers
outside the current prototype bounds, and invalid signatures. The active-policy
entry point additionally checks the expected chain ID, activation/expiry window,
a caller-configured multiplier ceiling, and a caller-supplied revocation
predicate. The trusted issuer public key and revocation state must come from
node-controlled, authenticated configuration/state; the caller must also
validate payment finality and product authorization. It does not issue
entitlements and contains no issuer private key.

This is not yet a production entitlement system. Consensus integration,
payment-finality proofs, issuer-key governance and rotation, a consensus-backed
revocation registry/state proof, product catalogue authorization, entitlement
persistence, API service, and end-to-end tests remain outstanding. Nodes must
not treat a client-supplied signed record as sufficient evidence of a settled
payment until those rules are implemented and ratified.
