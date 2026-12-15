# BTC Paid Participation Devices

## Approved product direction

Bitcoin Network supports an optional catalogue of virtual participation devices.
Users may purchase device entitlements with **BTC** or **USDT**. An active,
verified entitlement increases a participant's bounded participation weight,
which can improve that participant's relative share of an eligible reward
distribution.

A purchase is not a purchase of BTC, a guaranteed return, a guaranteed reward,
or a right to create blocks.

## Consensus boundaries

- The target block interval is 5 minutes (an average target of 288 blocks/day).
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
activation.

The multiplier affects only the participant's weight in a future deterministic
reward-share calculation. It does not increase the total reward budget. The
exact share formula, rounding, treatment of inactive devices, and epoch
accounting remain protocol specification work.

## Payments and entitlement verification

BTC and USDT are the approved payment options. The exact USDT network(s),
confirmation thresholds, BTC confirmation policy, payment address custody,
underpayment/overpayment handling, refunds, and treasury controls are not yet
selected. Do not accept production payments until these are specified and
independently reviewed.

A payment processor or backend may observe deposits, but a single backend must
not be able to mint BTC or unilaterally alter consensus state. Entitlements
must be represented by verifiable, replay-protected records with explicit
activation and expiry. Payment secrets and wallet private keys must never be
embedded in the mobile application.

## Abuse resistance and fairness

Before launch, specify and test:
- Sybil resistance that does not rely only on a spoofable device identifier.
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
Those features remain unimplemented and must not be advertised as operational.

## Signed entitlement verifier scaffold

The C core now includes a canonical, domain-separated Ed25519 signature
verification primitive for device entitlement records. Its signed payload binds
the chain ID, unique entitlement ID, participant ID, product ID, payment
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
