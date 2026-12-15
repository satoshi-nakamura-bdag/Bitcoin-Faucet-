# Bitcoin Network (BTC): Project Overview

**Document status:** Foundational project definition  
**Protocol status:** Pre-specification; not a launch-ready protocol  
**Official name:** Bitcoin Network  
**Ticker:** BTC  
**Consensus and participation concept:** Proof of Network Participation (PoNP) + V-SHA256 virtual participation engine

## 1. Project identity

Bitcoin Network (BTC) is an independent Bitcoin-inspired Layer 1 relaunch concept. It draws inspiration from Bitcoin's 2009-era principles of open participation, peer-to-peer networking, transparent rules, and a capped monetary design, while proposing a new participation and finality architecture. It is not the original Bitcoin network, not an official relaunch by Bitcoin's creator, and not affiliated with Bitcoin Core or Bitcoin Knots. Its central concept is Proof of Network Participation (PoNP), a proposed protocol for determining valid participation and distributing bounded rewards under deterministic network rules.

Bitcoin Network is not the original Bitcoin network, is not a token issued on Bitcoin, Ethereum, BNB Chain, or another existing network, and is not affiliated with Bitcoin Core, Bitcoin Knots, or their developers. The project intends to create its own blockchain, native asset, node software, and wallet infrastructure.

## 2. Mission

The project aims to make blockchain participation accessible without requiring conventional CPU/GPU proof-of-work mining. A mobile device may be used as a participation client, subject to protocol-defined eligibility and anti-abuse controls. The phone application is not itself a consensus engine and cannot create coins by reporting activity to a server.

The long-term goals are:
- An independently verifiable Layer 1 blockchain with BTC as its native asset.
- A formally specified Proof of Network Participation (PoNP) eligibility, proposer-selection, and reward model.
- Transparent, deterministic monetary accounting with a hard supply ceiling.
- Free participation, with optional paid participation entitlements only if their effects are fair, bounded, and consensus-verifiable.
- Secure node and wallet software, followed by mobile applications.
- Cryptographic agility and a carefully reviewed post-quantum migration path.

## 3. Native asset and monetary parameters

| Parameter | Current project decision |
| --- | ---: |
| Asset | BTC |
| Maximum supply | 21,000,000 BTC |
| Decimal precision | 8 places |
| Base units per BTC | 100,000,000 |
| Network participation distribution allocation | 18,900,000 BTC |
| Developer allocation | 1,100,000 BTC |
| Early-market reserve | 1,000,000 BTC |

These allocations sum to the 21,000,000 BTC maximum. They are allocation ceilings within the cap, not proof that all coins have been minted or distributed. The developer receiving address is intentionally unspecified until the wallet is ready. Project tooling must never request or handle the developer's private key or recovery phrase.

All consensus monetary calculations must use integer base units. Floating-point arithmetic is prohibited for consensus accounting.

## 4. Block timing and reward parameters

The current design targets:
- A nominal block interval of 5 minutes.
- An average target of 288 blocks per 24-hour day.
- An initial reward reference of 50 BTC.
- A planned reward halving every four months.

These are design parameters, not yet a complete issuance algorithm. The protocol must still define whether the 50 BTC value is a block budget, an epoch budget, or another quantity; how epoch boundaries are calculated; how rewards are divided; and how rounding, unused allocations, and the supply cap are enforced.

**Important supply finding:** Under a simplified model of exactly 120 days per epoch, 288 blocks per day, and a per-block reward beginning at 50 BTC and halving each epoch, the theoretical sum of all block rewards is approximately 3,456,000 BTC. That does not distribute the full 18,900,000 BTC network participation allocation. The difference is unresolved and must not be silently filled by extra issuance. The 21 million figure is a maximum, not a requirement to issue the entire amount.

## 5. Proof of Network Participation: intended role

PoNP is the project's proposed participation and reward-distribution mechanism. It is intended to replace conventional CPU/GPU mining as the route through which eligible participants contribute to the network's reward process.

The following principles are fixed at the project level:
- A mobile application may submit claims and proofs; it cannot mint coins.
- Nodes must independently verify protocol-valid claims and reward records.
- A client-reported clock, device status, or API response cannot independently authorize issuance.
- Claims must be replay-protected and bound to the chain, account, and validity period.
- Sybil resistance cannot depend on a single easily spoofed device identifier.
- Rewards must be deterministic, auditable, and bounded by the supply cap.

The approved architecture is verifiable eligibility, verifiable random proposer selection, and BFT checkpoint finality. The legacy engineering filename `POF_CONSENSUS_V1.md` is retained for source continuity; the project-facing mechanism is now called PoNP. Exact eligibility proofs, randomness, validator admission, BFT parameters, privacy properties, anti-Sybil assumptions, and reward formula remain unresolved.

## 6. Free and paid participation

Free participation is a core access principle. The product direction also allows optional paid virtual-device entitlements, with BTC and USDT identified as intended payment options.

A paid entitlement may eventually affect a participant's bounded relative weight in a reward-share calculation. It must never:
- Increase the network's block production rate.
- Guarantee a block, reward, return, or profit.
- Grant minting authority, validator status, finality control, or privileged consensus rights.
- Bypass claim verification, replay protection, or anti-abuse rules.

The exact paid tiers, prices, duration, multipliers, payment networks, and reward formula are not approved. The current 2.00x ceiling in the C scaffold is provisional engineering behavior, not a final commercial policy. Any higher multipliers remain proposals only.

## 7. Mobile application direction

The future BTC mobile application is intended to:
1. Register or sign in a participant.
2. Verify a phone number, subject to a privacy and abuse-resistance design.
3. Associate a BTC address using a wallet-generated signature challenge.
4. Submit participation claims or proofs.
5. Display reward states such as Pending, Available, and Paid.
6. Support a transparent withdrawal process and show transaction identifiers and confirmation status.

The application must not collect private keys or recovery phrases. A phone-number check alone is not proof of one human per account. Rewards must be derived from network-verifiable records, not solely from client or backend assertions. Automatic or manual payouts, minimum payout, fees, SMS provider, signer architecture, and confirmation policy remain undecided. No Mainnet payout system may be enabled before implementation, testing, and security review.

The mobile application is a later product phase. The blockchain protocol, node, and wallet foundations come first.

## 8. Security and post-quantum direction

BTC requires cryptographic agility across addresses, transaction authorization, node communication, and any consensus-signing mechanism eventually selected. The project will evaluate standardized post-quantum cryptography and a hybrid classical/post-quantum migration strategy.

This is a roadmap requirement, not a claim of current quantum resistance. Algorithms, encodings, libraries, migration rules, downgrade protections, performance, and independent review must be completed before any post-quantum security claim.

## 9. Development principles

- Specification before implementation: normative protocol rules must precede consensus-critical code.
- Independent verification: nodes, not mobile clients or a single service, determine protocol validity.
- Bounded issuance: no code path may exceed the hard supply cap.
- Explicit uncertainty: unresolved choices must remain marked as unresolved or proposed.
- Testability: every consensus rule needs deterministic test vectors and adversarial tests.
- Security review: wallet, networking, cryptography, issuance, and payout components require review before production use.
- Honest status reporting: prototypes and documentation must not be represented as a functioning blockchain or Mainnet.

## 10. Current development status

The repository is an early C engineering scaffold. It contains initial supply-allocation and amount-handling work, plus a preliminary device-weight module and project documentation. It is not yet a functioning blockchain.

The following are not yet complete: normative PoNP rules, block and transaction formats, node networking, consensus/finality, chain storage and synchronization, wallet key management, peer discovery, testnet, mobile application, payout infrastructure, and independent security audits.

## 11. Unresolved decisions register

The following matters require explicit specification and project approval:
- Meaning and scope of the 50 BTC initial reward.
- Reconciliation of the 18.9 million faucet allocation with the current halving model.
- Exact four-month epoch definition and activation point.
- PoNP eligibility proofs and Sybil-resistance model.
- Block proposer selection, fork choice, and finality.
- Reward-share calculation, rounding, unclaimed rewards, and account limits.
- Whether and how paid weights may affect reward shares.
- Payment networks, custody, confirmations, refunds, and entitlement issuance.
- BTC WIF network version bytes, address format, and transaction signature scheme. The wallet direction is documented in `docs/WALLET_PRIVATE_KEY_FORMAT_V1.md`; standard WIF requires secp256k1 and is not compatible with the current Ed25519 prototype.
- Post-quantum algorithms, hybrid format, and activation process.

No unresolved item in this list should be treated as an implemented or approved protocol rule.


## 12. Decentralized digital economy and AI Marketplace

Bitcoin Network's long-term mission is to develop a decentralized digital economy in which BTC is the network's native payment and service-fee asset. The participation mechanism is an onboarding and distribution layer; it is not the ultimate purpose of the project. BTC utility is intended to arise from real payments, services, applications, and network activity—not from a promised market price or guaranteed appreciation.

A core economic application is the **BTC AI Marketplace**, a planned marketplace connecting users and businesses with independent AI service providers.

### 12.1 Marketplace service categories

The marketplace is intended to support:
- **AI models:** access to language, image, audio, translation, and other inference models.
- **AI agents:** task-oriented agents that execute user-authorized workflows.
- **AI APIs and inference:** metered access to model endpoints and application interfaces.
- **Compute resources:** GPU and CPU capacity for inference and other approved workloads.
- **AI applications:** tools and applications offered by developers.
- **Training and customization:** fine-tuning, adaptation, evaluation, and model deployment services.
- **Data services:** lawful datasets, data preparation, annotation, and related services, subject to licensing, privacy, and provenance requirements.

### 12.2 On-chain and off-chain boundary

AI workloads are computationally intensive and are expected to execute off-chain on provider infrastructure. The BTC blockchain is not intended to execute large AI models as part of consensus. Instead, the network and supporting marketplace protocols may record or verify:
- Service listings and provider identities or references.
- Order terms, prices, budgets, and task commitments.
- Payment authorization, escrow where supported, and settlement.
- Usage receipts and provider-signed delivery evidence.
- Dispute outcomes or references to an agreed dispute process.

A cryptographic commitment or provider receipt does not, by itself, prove that an AI result is correct or useful. The marketplace must define service-specific verification, reproducibility where practical, evaluation, dispute, and refund procedures. Trusted hardware or third-party attestations, if ever used, must be optional design choices with explicit trust assumptions—not universal proof.

### 12.3 Provider trust and agent safety

Providers are expected to have verifiable accounts or identities, service histories, and reputation signals. Ratings must be protected against fake reviews, Sybil manipulation, retaliation, and collusion. Reputation is an aid to decision-making, not a substitute for technical verification.

AI agents must operate with explicit, bounded permissions. A user-authorized agent wallet must enforce spending limits, approved counterparties or service scopes where applicable, expiration, revocation, and auditable transaction records. Agents must not receive unrestricted control of a user's wallet or recovery material.

### 12.4 Marketplace economics

Users may pay for listed services in BTC. Providers may receive BTC after the agreed delivery and verification conditions are met. The marketplace may charge clearly disclosed service or settlement fees only under published rules. Pricing units, escrow design, dispute resolution, refunds, fee allocation, provider onboarding, and any platform revenue model remain to be specified.

The marketplace is a planned utility layer, not a guarantee of demand, income, liquidity, or BTC market value. No marketplace feature should create BTC outside the blockchain's issuance rules.

### 12.5 Scope and status

The AI Marketplace is an approved project direction and part of the intended economic vision. It is not yet implemented or live. Its detailed architecture, service verification standards, identity and privacy model, payment flows, security controls, and operating model require a separate specification, implementation, testing, and review.


## 13. Virtual PoNP participation units

The current engineering scaffold retains the legacy VFH (Virtual Faucet Hash), VFH/s (Virtual Faucet Hashrate), and VFD (Virtual Faucet Difficulty) identifiers. The proposed project-facing terminology is VNH (Virtual Network Hash), VNH/s (Virtual Network Hashrate), VND (Virtual Network Difficulty), and VShare (accepted virtual participation share). These are virtual protocol accounting units, not physical hashes or CPU/GPU proof-of-work.

Verified virtual participation is intended to inform block-proposer eligibility/weighting and assessment of network-node participation. The virtual difficulty parameter defines the qualification threshold for participation events. Nodes must independently validate all consensus-relevant records. A client dashboard may present pool-style statistics, but cannot authoritatively create or modify them.

Virtual participation units do not independently confer BFT voting power or validator membership. It does not create per-account blocks, change network block cadence, or guarantee a reward or block time. Formulas, scales, thresholds, node metrics, retargeting, caps, and paid-weight effects remain unset. See `VIRTUAL_POF_UNITS_V1.md`.


## 15. V-SHA256 virtual mining concept

V-SHA256 (Virtual SHA-256) is a proposed lightweight participation engine inside the mobile application. The name describes a virtual scheduling and share-accounting system only; it is not SHA-256, does not calculate cryptographic proof-of-work, and does not establish security through computational cost. It is intended to operate without CPU/GPU mining workloads by recording protocol-defined virtual participation events and adapting a virtual difficulty threshold. Any such event must be independently verifiable by nodes, bound to a chain/epoch/participant context, and protected against replay and Sybil abuse. V-SHA256 cannot mint coins, independently select final blocks, grant BFT voting rights, or guarantee rewards. Network security remains dependent on cryptographic validation, a robust randomness and eligibility design, and BFT finality.

The exact virtual-share formula, difficulty adjustment window, caps, anti-abuse evidence, and randomness construction remain research items and are not yet consensus parameters.
