# Bitcoin Network (BTC)
## A Bitcoin-Inspired Network Relaunch with Proof of Network Participation

**Whitepaper status:** Draft 0.1 — foundational concept, not a final protocol specification  
**Project:** Bitcoin Network  
**Native asset:** BTC  
**Proposed participation model:** Proof of Network Participation (PoNP)
**Virtual participation engine:** V-SHA256 (not cryptographic SHA-256 or proof-of-work)

---

## Abstract

Bitcoin Network (BTC) is an independent Bitcoin-inspired Layer 1 relaunch concept. It seeks to revive the spirit of open participation and peer-to-peer monetary networking associated with Bitcoin's 2009 launch, while introducing a different consensus architecture based on verifiable participation, proposer selection, and BFT finality. Its proposed Proof of Network Participation (PoNP) model aims to make participation accessible through ordinary devices without relying on conventional CPU/GPU proof-of-work mining. The project defines a hard maximum supply of 21 million BTC and intends to make reward accounting deterministic, independently verifiable, and resistant to duplicate claims and abuse.

This document establishes the project's purpose, asset parameters, design principles, and known open questions. It does not claim that PoNP consensus, a production blockchain, a wallet, or post-quantum protection has already been implemented. Critical consensus details remain under specification and must be resolved before a testnet or Mainnet launch.

## 1. Introduction

Many blockchain reward systems depend on specialized mining hardware, delegated capital, or centralized distribution services. Bitcoin Network explores another direction: a network in which eligible participation can be recognized and rewarded according to transparent protocol rules.

The participation interface is a distribution and onboarding mechanism; it does not give a website operator or mobile application unilateral authority to create currency. BTC issuance must be constrained by the blockchain's own deterministic rules. A participant's phone may interact with the network, but it cannot decide that a reward is valid simply by asserting that work was performed.

Bitcoin Network is a new, independent network and native asset. It is not the original Bitcoin network, is not an official continuation or relaunch authorized by Satoshi Nakamoto, and is not affiliated with Bitcoin Core or Bitcoin Knots. The ticker BTC is already widely associated with the original Bitcoin; using it may cause market, wallet, exchange, and user confusion and requires careful legal and ecosystem review.

## 2. Objectives and non-objectives

### 2.1 Objectives

1. Create an independent Layer 1 blockchain with BTC as its native asset.
2. Specify PoNP as a verifiable participation and reward-distribution mechanism.
3. Enable accessible participation through mobile clients without conventional CPU/GPU mining.
4. Keep total issuance within a hard 21 million BTC maximum.
5. Make claims, reward calculations, and monetary state independently verifiable by nodes.
6. Preserve a free participation path.
7. Explore optional paid participation entitlements without selling block production, consensus authority, or guaranteed returns.
8. Design cryptographic agility and a safe post-quantum migration path.

### 2.2 Non-objectives

- Rebranding or modifying Bitcoin itself.
- Issuing BTC as an ERC-20, BEP-20, or other third-party chain token.
- Claiming that a mobile application can mine blocks or mint coins on its own.
- Promising fixed income, guaranteed rewards, or investment returns.
- Claiming quantum resistance before implementation and independent review.

## 3. System overview

The intended system has several cooperating components:

- **Blockchain nodes:** independently validate blocks, transactions, claims, and monetary state according to the eventual protocol specification.
- **PoNP participation layer:** defines eligibility evidence and the rules by which valid participation can influence reward distribution. Its exact mechanism remains to be specified.
- **Native BTC asset:** the unit used for transfers and protocol-defined rewards.
- **Wallet software:** creates and protects user keys, signs transactions and ownership challenges, and displays balances and transaction status.
- **Mobile participation client:** submits claims or proofs and displays network-derived reward information. It is not a minting authority.
- **Optional entitlement service:** may verify payment for a paid participation entitlement, but must not be able to mint BTC or unilaterally rewrite consensus state.

The boundary between off-chain services and consensus-critical validation must be specified precisely. A centralized service may assist with phone verification, payment observation, or user experience, but a service response alone cannot authorize BTC issuance.

## 4. Native asset and monetary policy

### 4.1 Units and maximum supply

BTC has eight decimal places.

- 1 BTC = 100,000,000 base units.
- Maximum supply = 21,000,000 BTC.
- Maximum base units = 2,100,000,000,000,000.

Consensus monetary arithmetic must use integer base units. Floating-point values must not be used to validate transactions, calculate issuance, or update balances.

### 4.2 Allocation

| Allocation | Amount | Share of maximum |
| --- | ---: | ---: |
| Network participation distribution budget | 18,900,000 BTC | 90.000000% |
| Developer allocation | 1,100,000 BTC | 5.238095% |
| Early-market reserve | 1,000,000 BTC | 4.761905% |
| **Total** | **21,000,000 BTC** | **100%** |

These are allocations within the maximum supply, not additional supply. The allocation table does not by itself define when coins become spendable, how they are minted, or which transactions release them. Those rules must be defined in the monetary specification.

The developer receiving address is intentionally left unspecified until wallet construction is ready. No project tool or contributor should request or handle the developer's private key or recovery phrase.

### 4.3 Block timing and reward schedule concept

The current design parameters are:
- Target block interval: 5 minutes.
- Target average: 288 blocks per 24-hour day.
- Initial reward reference: 50 BTC.
- Planned halving interval: four months.

A target interval is an average, not a guarantee that exactly 288 blocks will be produced every day.

The meaning of the 50 BTC value is not yet settled. It must not be interpreted as 50 BTC for every device, every account, or every claim. The protocol must define whether it is a per-block reward budget, a claim ceiling, an epoch parameter, or another quantity.

### 4.4 Issuance arithmetic issue

A material economic issue must be resolved before the issuance schedule can be finalized.

Under a simplified illustration in which each epoch lasts exactly 120 days, the chain produces an average of 288 blocks per day, and the per-block reward begins at 50 BTC and halves once per epoch:

- Blocks per illustrative epoch: 120 × 288 = 34,560.
- Initial-epoch rewards: 34,560 × 50 = 1,728,000 BTC.
- The infinite geometric sum across successive halvings: 1,728,000 × 2 = 3,456,000 BTC.

This is substantially below the 18,900,000 BTC network participation allocation. Therefore, the current block-reward concept does not distribute the full network participation allocation under these assumptions. The difference is not permission to mint additional coins. The project must explicitly decide whether the allocation is a maximum budget that may remain partly unissued, or whether a different, fully specified distribution mechanism is intended.

The exact calendar meaning of "four months," reward activation, integer rounding, the smallest payable unit, and the final issuance boundary must also be specified. The 21 million maximum remains a cap, not a promise that all 21 million BTC will enter circulation.

## 5. Proof of Network Participation

### 5.1 Concept

Proof of Network Participation (PoNP) is the proposed participation, proposer-eligibility, and reward-distribution model. It is intended to recognize eligible participation without conventional CPU/GPU proof-of-work mining.

PoNP must be a protocol rule set, not merely an application feature or a centralized centralized participation website. Independent nodes must be able to verify whether a claim is valid and whether its resulting reward is permitted.

### 5.2 Required properties

The eventual PoNP specification must provide:
- A precise definition of an eligible participant and valid participation evidence.
- A deterministic validation procedure that independent nodes can execute.
- Replay protection and unique claim identifiers.
- Binding of claims to the correct chain, account, and validity period.
- A threat model covering Sybil identities, automation, collusion, spoofed devices, and compromised clients.
- Privacy rules for personal and device-related evidence.
- Deterministic reward calculation, integer rounding, and cumulative issuance checks.
- Rules for rejected, expired, duplicated, disputed, or unclaimed rewards.
- Clear block-proposal, fork-choice, and finality rules.

### 5.3 Approved consensus architecture

The project owner has approved an architecture based on verifiable participant eligibility, verifiable random selection of a block proposer from the eligible set, and BFT checkpoint finality. Paid participation must not guarantee block production or rewards and must not purchase proposer authority or BFT voting power.

The existing engineering reference [POF_CONSENSUS_V1.md](POF_CONSENSUS_V1.md) retains its historical filename for repository continuity; project-facing documentation uses PoNP. Cryptographic primitives, validator admission rules, quorum details, randomness generation, and other normative protocol parameters remain unresolved.

### 5.4 Mobile participation

A mobile client may collect user input, maintain a session, prepare a claim, and submit protocol-defined evidence. It must not:
- Mint BTC locally.
- Determine its own reward as authoritative.
- Use a local clock as the sole proof of eligibility.
- Treat a successful API response as final settlement.
- Store server-side signing secrets or user wallet private keys.

Network nodes must validate the claim and record any reward under consensus rules.

## 6. Free and paid participation

The project intends to preserve a free participation route. It also explores optional paid virtual-device entitlements, with external payment assets identified as possible methods; payment support and asset denominations remain unresolved.

A paid entitlement may eventually increase a participant's bounded relative weight in a reward-share formula. This concept remains subject to final specification and approval. No final tier schedule, price list, multiplier, entitlement duration, payment network, or reward formula is established by this draft.

Paid participation must not:
- Create additional blocks or change the target block interval.
- Guarantee a reward, block, return, or profit.
- Grant the purchaser validator status, proposer authority, voting power, finality control, or minting rights.
- Bypass the same claim verification and anti-abuse controls that apply to free participants.

A purchase is an entitlement to participate under published rules, not a purchase of BTC or a guaranteed financial outcome. Payment processing must be separated from consensus issuance. Production payments must not be accepted until custody, confirmations, refunds, payment monitoring, entitlement records, and security controls are specified and reviewed.

## 7. Wallet and transaction model

A native BTC wallet is required before the network can be considered usable. The wallet must generate and protect user-controlled keys, derive or manage BTC addresses, sign transactions, and verify transaction status.

The mobile application may associate a BTC address by asking the wallet to sign a fresh challenge. The user must never provide a private key or recovery phrase to the app, a web service, or project contributors.

The following are not yet specified: address encoding, transaction serialization, signature algorithms, fee policy, account or UTXO model, key derivation, backup format, and transaction confirmation/finality semantics. They must be defined before wallet implementation is treated as production-ready.

## 8. Network participation application and reward settlement

The future application is expected to provide:
1. Participant registration and phone verification.
2. BTC address association through a wallet-signed challenge.
3. Submission of participation claims.
4. Reward history with Pending, Available, and Paid states.
5. Manual or automatic withdrawal, once safe settlement rules exist.
6. Transaction identifiers and network confirmation status.

Phone verification is not equivalent to one-human-one-account identity. Additional Sybil controls and privacy protections are necessary.

The reward ledger must be based on protocol-verifiable records. A backend database or mobile client must not be able to fabricate rewards. Duplicate payout prevention, retry behavior, minimum payout, fees, signer architecture, and confirmation thresholds remain open. Mainnet payouts must remain disabled until the full system is implemented, tested, and independently reviewed.

## 9. Security and post-quantum roadmap

Post-quantum cryptographic agility is a design objective. The project will evaluate standardized post-quantum signature and key-establishment mechanisms, including whether and how hybrid classical-plus-post-quantum formats can be introduced.

The design must address:
- Versioned key, address, and signature formats.
- Transaction authorization and any future validator or block-signing signatures.
- Secure transport and key establishment.
- Hybrid transition and downgrade resistance.
- Key rotation, recovery, and migration of existing balances.
- Mobile performance, implementation maturity, and independent cryptographic review.

No algorithm is declared active by this draft. BTC must not be advertised as quantum-resistant until relevant components are implemented, tested, reviewed, and activated through an explicit protocol upgrade.

## 10. Development and launch phases

The project follows a specification-first sequence:

1. **Project definition and whitepaper:** establish identity, scope, fixed decisions, and unresolved questions.
2. **Normative protocol specification:** define PoNP, blocks, transactions, monetary state, fork choice, finality, networking, and threat model.
3. **Cryptographic and wallet specification:** select encodings, key management, transaction authorization, and PQ migration strategy.
4. **Core implementation:** implement consensus-critical rules with deterministic test vectors and adversarial tests.
5. **Private testnet:** test synchronization, forks, claims, reward accounting, restarts, and network attacks.
6. **Public testnet:** invite external operators and publish test procedures and known limitations.
7. **Independent review:** audit consensus, cryptography, wallet, networking, and payout components.
8. **Mainnet readiness:** publish genesis parameters, reproducible builds, release procedures, monitoring, and incident response before launch.

A roadmap milestone is not evidence that the corresponding feature is already implemented.

## 11. Risks and open research

Key risks include:
- Sybil attacks and automated claim farming.
- Centralization of identity, eligibility, or payment services.
- Collusion and manipulation of participation evidence.
- Unclear or excessive paid-weight effects.
- Reward rounding, duplicate claims, and state-recovery errors.
- Consensus instability or inadequate finality assumptions.
- Wallet key compromise and unsafe payout custody.
- Cryptographic migration risks and immature implementations.

The protocol specification must state which attacks are in scope, the assumptions required for security, and what happens when an assumption fails. Marketing language must not imply that these risks have already been solved.

## 12. Decentralized digital economy and BTC utility

### 12.1 Beyond a distribution mechanism

Bitcoin Network is intended to become a decentralized digital economy, not merely a distribution application. BTC is designed as the native asset for payments, service purchases, and protocol-defined fees across the ecosystem. PoNP is a mechanism for distributing participation opportunities and introducing users to the network; it is not the project's end goal.

The project's intended utility must come from useful services and real economic activity. A defined supply cap or a marketplace does not guarantee a market price, liquidity, demand, or appreciation. The project makes no promise of profit or fixed returns.

### 12.2 BTC AI Marketplace

A central planned application is the **BTC AI Marketplace**, a decentralized marketplace where independent providers can offer AI capabilities and users or businesses can purchase them using BTC.

Planned categories include:
- AI model access and inference for language, image, audio, translation, and other model types.
- AI agents that perform bounded, user-authorized tasks.
- Metered AI APIs and inference endpoints.
- GPU and CPU compute resources for AI workloads.
- AI applications and developer tools.
- Model training, fine-tuning, customization, evaluation, and deployment.
- Lawfully supplied datasets, data preparation, annotation, and related data services.

### 12.3 Architecture: off-chain execution, verifiable settlement

Large AI workloads are expected to run off-chain on provider infrastructure. They are not part of blockchain consensus and are not executed by every BTC node. The marketplace layer may use the blockchain to anchor service listings or references, order terms, task commitments, payment authorization, escrow where implemented, usage receipts, and settlement records.

Providers may submit signed delivery receipts and usage evidence. A receipt or hash commitment alone cannot prove that an AI output is accurate, safe, or useful. Each service category therefore needs an appropriate verification and dispute model, which may include reproducible checks, independent evaluation, user acceptance, or carefully scoped attestations. Any trust assumptions must be disclosed.

### 12.4 Provider reputation and service integrity

The marketplace is intended to support provider profiles, verifiable service histories, transparent pricing, and user feedback. Reputation mechanisms must address fake reviews, Sybil activity, collusion, and retaliation. Ratings are informational signals and must not be represented as proof of technical correctness.

Service terms should state the deliverable, price, usage limits, delivery conditions, data handling, and refund or dispute process before a user commits funds. Provider payment should follow the published completion and acceptance rules. Fees, escrow conditions, refunds, and dispute adjudication remain unresolved design topics.

### 12.5 AI agents and wallet permissions

AI agents may interact with marketplace services or initiate payments only under explicit user authorization. Any agent wallet or delegated signing capability must enforce bounded spending limits, scope restrictions, expiration, revocation, and auditable activity. Agents must not receive unrestricted access to a user's private keys or recovery phrase. The wallet and authorization architecture requires a dedicated security specification.

### 12.6 BTC's role in the wider economy

BTC is intended to be the payment asset for marketplace purchases and provider compensation, as well as other network-supported payments and services. This creates a practical use case: users acquire services, providers earn compensation, and the network records the agreed payment and settlement. The design must avoid artificial demand, mandatory purchases, guaranteed returns, or issuance outside consensus rules.

The marketplace may later expand to general digital services, merchant payments, computing, storage, and smart-contract escrow. Each service must be introduced with clear terms, transparent fees, and appropriate consumer, privacy, security, and legal safeguards.

### 12.7 Status

The AI Marketplace and broader decentralized digital economy are approved project directions, not live products. Marketplace software, provider onboarding, AI execution integrations, verifiable usage, escrow, dispute handling, and agent-wallet controls have not yet been completed. They require separate specifications, implementation, testing, and security review.

## 13. Conclusion

Bitcoin Network proposes an independent Bitcoin-inspired blockchain centered on accessible participation through PoNP, lightweight virtual participation accounting, and BFT finality. Its fixed maximum supply, mobile-first direction, free participation principle, optional paid-entitlement concept, and post-quantum design objective establish the project's intended identity.

The central research and engineering task remains the definition of a secure, decentralized, deterministic PoNP protocol. Until that work is complete and implemented, BTC is a project under development—not an operational blockchain or a Mainnet currency.

---

## Appendix A — Status of key decisions

| Topic | Status |
| --- | --- |
| Project name and ticker | **DECIDED:** Bitcoin Network / BTC |
| Independent native blockchain | **DECIDED** |
| Maximum supply and precision | **DECIDED:** 21 million; 8 decimals |
| Allocation split | **DECIDED:** 18.9M / 1.1M / 1.0M |
| Five-minute target block interval | **DECIDED as target** |
| 288 average blocks/day | **DERIVED target** |
| 50 BTC initial reward reference | **DECIDED as reference; semantics unresolved** |
| Four-month halving | **DECIDED as intended interval; exact epoch rule unresolved** |
| PoNP architecture: verifiable eligibility, random proposer selection, BFT finality | **APPROVED ARCHITECTURE; parameters unresolved** |
| PoNP architecture: verifiable eligibility, random proposer selection, BFT finality | **APPROVED ARCHITECTURE; parameters unresolved** |
| Free participation | **DECIDED as product principle** |
| Paid participation | **PROPOSED direction; exact tiers and effects unresolved** |
| External payment asset options | **UNRESOLVED; operational details and denominations require approval** |
| Decentralized digital economy as project mission | **DECIDED; implementation planned** |
| BTC AI Marketplace | **DECIDED project direction; not implemented** |
| Off-chain AI execution with verifiable payment/settlement | **DESIGN DIRECTION; detailed protocol unresolved** |
| Post-quantum cryptographic agility | **DECIDED as design objective; not implemented** |
| Wallet and mobile application | **PLANNED; not production-ready** |


## 14. Virtual PoNP participation units: VNH and VND

The project introduces dedicated virtual participation units for PoNP: **VFH** (Virtual Network Hash), **VFH/s** (Virtual Network Hashrate), **VFD** (Virtual Network Difficulty), and **VShare** (an accepted virtual participation share). These are protocol accounting units, not physical hashes or conventional proof-of-work.

VFH-derived participation records are intended to inform both (a) the relative eligibility/weighting used by verifiable block-proposer selection and (b) the assessment of verified network-node participation and service contribution. VFD regulates the qualification threshold for participation events under rules that every validating node must independently verify. The future client may display mining-pool-style statistics, but displayed figures must be derived from canonical network state.

This design does not give each account its own block, change the network block interval, guarantee a reward time, or allow clients to mint participation units. A selected proposer still creates only a candidate block, which must pass independent validation and BFT finality. VFH alone does not grant BFT validator membership or voting power; validator admission and voting remain governed by separate BFT rules.

The VFH scale, VFH/s calculation, VFD formula and retargeting, VShare proof, eligible-set weighting, node metrics, caps, epoch boundaries, and paid-entitlement effects remain **UNSET**. No numeric dashboard example is a protocol parameter. The normative design status and required security properties are documented in [VIRTUAL_POF_UNITS_V1.md](VIRTUAL_POF_UNITS_V1.md).


## 14. V-SHA256: virtual mining and adaptive participation difficulty

### 14.1 Purpose

V-SHA256 (Virtual SHA-256) is a proposed lightweight participation engine intended to run within the mobile application. It is designed to provide a familiar mining-style experience—virtual shares, participation rates, and adaptive difficulty—without conventional CPU/GPU proof-of-work workloads.

### 14.2 What V-SHA256 is—and is not

V-SHA256 is a virtual accounting and scheduling mechanism. It is **not** the SHA-256 cryptographic hash function, does not compute Bitcoin-style proof-of-work, and does not establish security by making an attacker expend computational energy. The name must not be used to imply equivalence with SHA-256 or Bitcoin mining. Any real cryptographic hashes used by the protocol remain separate, explicitly specified cryptographic operations.

### 14.3 Intended operation

The application may maintain virtual participation sessions and submit candidate share records. A network-defined virtual difficulty controller may adjust the qualification threshold according to a published epoch or time-window rule. Nodes—not the phone's display or a centralized server—must validate accepted shares, participant eligibility, chain and epoch binding, replay protection, and any effect on proposer eligibility. The app must not be trusted to declare its own accepted shares.

### 14.4 Security boundary

V-SHA256 does not by itself protect the blockchain against Sybil attacks, forged identities, collusion, or consensus takeover. It cannot mint coins, independently finalize blocks, confer validator status, or grant BFT voting power. PoNP eligibility controls, secure and unbiased proposer randomness, transaction/block validation, and BFT finality remain the actual security-critical layers. The system must not claim zero energy use: a phone still consumes energy for the application, networking, and device operation, even if no intensive mining computation is performed.

### 14.5 Parameters requiring research

The virtual-share representation, difficulty adjustment window and formula, participation caps, anti-automation evidence, Sybil-resistance assumptions, randomness construction, and exact relationship to proposer eligibility remain unspecified. They must be defined, tested against adversarial behavior, and independently reviewed before activation as consensus rules.

## 15. Relaunch principles and project status

The phrase "Bitcoin relaunch" describes the project's inspiration and design ambition, not an assertion that it is the original Bitcoin or that it inherits Bitcoin's network, ledger, users, keys, mining history, or legitimacy. Bitcoin Network must establish its own genesis, network identifiers, consensus rules, software, wallet formats, and security model. No BTC balance or Bitcoin-chain state is transferred by this naming or design change.

The project remains under development. This whitepaper is a design document, not evidence of a functioning Mainnet, completed consensus, audited security, or guaranteed economic outcomes.
