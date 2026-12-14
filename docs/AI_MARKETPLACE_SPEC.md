# BTCF AI Marketplace Specification

**Status:** Approved project direction; pre-implementation specification  
**Network asset:** BTCF  
**Execution model:** Off-chain AI workloads with verifiable marketplace payment and settlement

## 1. Purpose

The BTCF AI Marketplace is a planned core application of the Bitcoin Faucet decentralized digital economy. It connects users and businesses with independent providers of AI models, agents, compute, APIs, applications, training, and data services. BTCF is intended to be the native payment asset for marketplace purchases and provider compensation.

The marketplace is not live and this document does not claim implemented functionality.

## 2. Goals

- Create practical demand for BTCF through useful services.
- Enable independent providers to list and monetize AI capabilities.
- Give customers transparent prices, terms, usage records, and dispute paths.
- Support verifiable payment authorization and settlement.
- Keep heavy AI execution off-chain and outside blockchain consensus.
- Protect user funds, data, privacy, and delegated agent permissions.

## 3. Service categories

1. **Model inference:** language, image, audio, translation, embedding, and other model endpoints.
2. **AI agents:** bounded agents executing tasks authorized by users.
3. **AI APIs:** metered endpoints and developer integrations.
4. **Compute:** GPU/CPU resources for inference, evaluation, and approved workloads.
5. **Applications:** AI-powered software and tools.
6. **Training and customization:** fine-tuning, adaptation, evaluation, and deployment.
7. **Data services:** lawful datasets, preparation, annotation, and provenance services.

Each listing must declare provider identity, service description, price and pricing unit, resource or usage limits, delivery conditions, data handling terms, and refund/dispute policy.

## 4. System architecture

### 4.1 On-chain responsibilities

Subject to the final capabilities of the BTCF protocol and wallet, on-chain records or transactions may support:
- Provider identity keys or references to signed provider profiles.
- Listing or order commitments and versioned terms.
- Payment authorization and escrow contracts, if supported by the chain.
- Provider payment and marketplace fee settlement.
- References or commitments to signed usage receipts and dispute outcomes.

Sensitive prompts, private datasets, model weights, and large AI outputs should not be placed on-chain by default.

### 4.2 Off-chain responsibilities

Provider infrastructure performs model inference, agent execution, compute jobs, training, and data processing. Marketplace services may handle discovery, routing, metering, encrypted data transfer, and user interfaces. These services must not be able to create BTCF or override consensus state.

### 4.3 Evidence and verification

A provider may issue a signed receipt containing a unique order ID, service/version identifier, metered usage, timestamps, delivery reference, and agreed completion evidence. The protocol must define canonical receipt formats, replay protection, provider key rotation, and how evidence is linked to payment.

A hash commitment or provider signature proves integrity or origin of a statement; it does not prove the AI answer is correct. Verification must be service-specific and may include reproducible computation, independent evaluation, user acceptance, challenge sampling, or disclosed third-party attestations. Each method must document its trust assumptions and limitations.

## 5. Marketplace payment lifecycle

A proposed order lifecycle is:

1. Customer selects a listing and reviews versioned terms.
2. Customer authorizes a BTCF payment or escrow deposit within a stated budget.
3. Provider accepts the order and executes the service off-chain.
4. Provider submits a signed usage/delivery receipt.
5. Completion is checked according to the service's published verification and acceptance rules.
6. Payment is released or settled according to those rules.
7. Disputes, partial completion, cancellation, and refunds follow the published policy.

This is a proposed workflow. Escrow availability depends on the final smart-contract or settlement design. Do not advertise trustless escrow until the chain supports and audits it.

## 6. Provider identity and reputation

Provider profiles should bind to cryptographic keys or another defined verifiable identity mechanism. Reputation may incorporate completed orders, verified customer feedback, dispute outcomes, service uptime, and independently measured quality.

Anti-abuse controls must address fake reviews, Sybil identities, collusion, review bribery, retaliation, and manipulation. Reputation scores must be explainable and must not be treated as cryptographic proof of service quality.

## 7. AI agent permissions and wallet safety

Agents may receive only explicitly delegated capabilities. Any agent wallet or payment authorization must support:
- Maximum spend per order and over a defined period.
- Allowed service categories or approved providers, where configured.
- Expiration and immediate revocation.
- Human confirmation above configured thresholds.
- Transaction and action logs.
- Separation between agent credentials and the user's primary wallet keys.

Agents must never request or receive the user's recovery phrase or unrestricted private-key access. Key custody and delegated authorization require a dedicated security design.

## 8. Privacy, safety, and data rights

The marketplace must define data minimization, encryption in transit and at rest, retention and deletion policies, access controls, incident response, and user consent. Providers must disclose whether prompts or outputs are retained or used for model training. Data listings must establish lawful rights, licensing, provenance, and restrictions. Sensitive personal data should not be published on-chain.

Service policies must address prohibited content and misuse, provider responsibilities, customer responsibilities, and applicable legal requirements. The marketplace should provide a process for reporting abuse and handling security incidents.

## 9. Fees and economics

BTCF is intended to pay for marketplace services. A marketplace fee may be considered, but its rate, recipient, distribution, and any relationship to network transaction fees remain undecided. Pricing may be per request, token, second, compute unit, dataset, subscription, or fixed deliverable, but every listing must disclose the unit and measurement method.

No provider income, customer savings, BTCF price, liquidity, or investment return is guaranteed. Marketplace activity must never authorize issuance beyond consensus rules or the 21,000,000 BTCF cap.

## 10. Reliability and dispute handling

The design must cover provider downtime, incomplete work, inaccurate metering, duplicate receipts, delayed delivery, malicious outputs, cancellation, partial refunds, and chain reorganization or transaction failure. Dispute procedures, evidence windows, adjudicators (if any), appeal rights, and refund funding must be specified before real-value operation.

## 11. Security requirements

Before launch, the marketplace requires threat modeling and review of:
- Provider and customer authentication.
- Receipt signing and replay protection.
- Payment authorization, escrow, and settlement.
- API keys, secrets, and provider infrastructure.
- Agent permission boundaries and wallet integration.
- Prompt injection and tool-use risks for agents.
- Data isolation, privacy, and supply-chain security.
- Fraud, collusion, Sybil attacks, and denial of service.
- Upgrade, incident response, and key-compromise procedures.

## 12. Phased delivery

1. Finalize architecture, threat model, terminology, and service-specific evidence.
2. Build a non-custodial catalog and provider profiles without real-value payments.
3. Integrate BTCF testnet payments and signed usage receipts.
4. Add verification, acceptance, dispute, and refund workflows.
5. Add agent integrations with strict spending controls.
6. Conduct independent security and economic reviews.
7. Consider production launch only after testnet evidence, audits, operational readiness, and legal review.

## 13. Open decisions

- Provider identity and onboarding model.
- Listing storage and content-addressing approach.
- Receipt schema and verification levels by service type.
- Escrow and smart-contract capability of the eventual BTCF chain.
- Dispute resolution and refund authority.
- Marketplace fee and fee recipients.
- Pricing and metering standards.
- Agent wallet and delegated authorization design.
- Privacy, retention, and data residency requirements.
- Provider collateral or service guarantees, if any.

No unresolved item is an implemented or approved consensus rule.
