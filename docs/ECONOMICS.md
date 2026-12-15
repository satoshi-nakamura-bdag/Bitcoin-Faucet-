# BTC Monetary Design

## Fixed maximum supply

The protocol maximum is 21,000,000 BTC, represented with 8 decimal places (100,000,000 base units per BTC). All consensus accounting must use integer base units. Floating-point arithmetic must never be used for consensus monetary calculations.

## Initial allocation

| Allocation | BTC | Share of cap |
| --- | ---: | ---: |
| Developer allocation | 1,100,000 | 5.238095% |
| Early-market reserve | 1,000,000 | 4.761905% |
| network participation distribution budget | 18,900,000 | 90.000000% |
| **Total** | **21,000,000** | **100%** |

All three allocations are subdivisions of the cap, not additional supply. The developer receiving address is intentionally not specified here. No private key or recovery phrase is to be requested, stored, or transmitted by project tooling.

## Timing and reward references

- Target block interval: 5 minutes.
- Target average production: 288 blocks per 24-hour day.
- Initial reward reference: 50 BTC.
- Planned halving interval: 4 months.

The 288-block figure is an average target derived from the five-minute interval, not a guaranteed daily block count. Actual block production may vary with network conditions and the eventual consensus mechanism.

These parameters do not yet define a safe issuance schedule. In particular, a 50 BTC reward per device or per claim every block would be incompatible with a bounded supply unless claim volume and payout rules were strictly constrained.

Before activation, the protocol specification must define:
1. The exact UTC epoch boundary and how four-month periods are calculated.
2. Whether 50 BTC denotes a block budget, epoch budget, claim ceiling, or another quantity.
3. A deterministic claim eligibility and anti-Sybil model.
4. Reward division, integer rounding, dust handling, and unclaimed budget treatment.
5. A consensus-enforced cumulative issuance ceiling and behavior at the cap.
6. Reorganization, replay, restart, and state-recovery behavior that cannot duplicate claims or allocations.

No implementation may mint based solely on a mobile application's local clock, UI state, or self-reported device status.
