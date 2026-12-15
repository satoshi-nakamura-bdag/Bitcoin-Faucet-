# BTC Faucet Application Specification

## 1. Purpose

The BTC Faucet application is the participant-facing client for registering a phone, linking a BTC receiving address, participating in the Proof of Network Participation (PoNP) reward system, tracking eligible rewards, and receiving on-chain payouts.

The application is not a block producer by itself. It must not create blocks, mint coins, or bypass consensus rules. Participation weight affects eligibility only as defined by the network protocol.

## 2. Participant onboarding

1. The participant creates an application account.
2. The participant submits a phone number and completes one-time SMS verification.
3. The participant enters a BTC receiving address.
4. The service validates the address against the active BTC network and address format.
5. The participant proves control of the address by signing a server-provided, single-use challenge with the wallet. The private key never leaves the participant's wallet or device.
6. The verified phone and verified address are linked to the account. Address changes require a fresh ownership challenge and a security cooldown.

SMS verification proves access to a phone number; it does not prove wallet ownership or establish one-person-one-account identity.

## 3. Participation and reward accounting

The application displays:
- Participation device and effective weight.
- Current participation status.
- Eligible shares or protocol-defined contribution records.
- Pending rewards.
- Available rewards.
- Paid rewards and payout transaction IDs.

Reward calculations must be derived from authenticated PoNP records and consensus-approved reward accounting. Client-reported activity must never be sufficient to credit rewards.

Free and paid devices use the same consensus and block rules. Paid tiers may change only the protocol-approved participation weight. They do not guarantee blocks, rewards, income, or a fixed number of successful contributions.

## 4. Payout preferences

Each participant can choose:
- Automatic payout when the available balance reaches the configured minimum.
- Manual payout request after the available balance reaches the configured minimum.

The minimum payout is a network/service configuration and remains UNSET until separately approved. The application must show the current threshold and any network fee before confirmation.

Pending rewards are not spendable. Only finalized, available rewards may enter the payout queue.

## 5. Payout processing

1. The payout service selects eligible available balances.
2. It creates a durable payout record with a unique idempotency key.
3. It validates the destination address and amount against available balance, minimum payout, fee policy, and supply limits.
4. A dedicated hot-wallet signer or secure signing service creates and signs the transaction. Application servers must not expose signing keys.
5. The transaction is broadcast to the BTC network.
6. The payout record moves through explicit states: QUEUED, SIGNED, BROADCAST, CONFIRMED, or FAILED.
7. The transaction ID and confirmation status are shown to the participant.
8. Retries must reuse the same payout intent and must never pay the same reward twice.

A payout is not considered complete merely because a transaction was constructed or broadcast. It is complete only after the configured network confirmation/finality condition is met.

## 6. Security and abuse prevention

- Never request, collect, transmit, or store participant private keys or recovery phrases.
- Verify phone numbers with expiring, rate-limited OTP codes.
- Prove BTC address ownership with a nonce-based signature challenge.
- Prevent replay of address challenges and payout requests.
- Apply rate limits, device/account risk controls, and Sybil-abuse detection.
- Treat VPN/proxy detection as a risk signal only; do not claim it can be blocked reliably.
- Keep an auditable ledger for every reward credit, adjustment, and payout.
- Use database transactions and unique constraints to prevent duplicate credits and payouts.
- Protect account changes with re-authentication and notifications.
- Never let paid-device status override consensus or supply limits.

## 7. Core application screens

- Welcome / Sign In
- Phone Verification
- Link BTC Wallet
- Dashboard
- Participation / Device Tier
- Reward History
- Payout Settings
- Payout History and Transaction Details
- Security and Account Settings

## 8. Backend components

- Account and phone-verification service
- BTC address validation and signature-challenge service
- PoNP participation ingestion and verification
- Reward ledger and balance service
- Payout policy and queue service
- BTC node / wallet RPC integration
- Secure transaction signer
- Audit, monitoring, and abuse-detection services

The reward ledger must be reconcilable against finalized network records and on-chain payouts.

## 9. Decisions still required before real payments

The following must remain configurable or explicitly unset until approved:
- Minimum payout amount.
- Network fee policy and who pays the fee.
- Required payout confirmations/finality.
- Automatic payout batching interval.
- SMS provider and privacy/retention policy.
- Secure signer architecture and operational key custody.
- Exact PoNP contribution record and reward-allocation rules.

No real-money or mainnet payouts should be enabled until these decisions, the wallet integration, and security reviews are complete.

## 10. Development stages

1. Implement address format validation and signed ownership challenges.
2. Implement account, phone verification, and reward-ledger data models.
3. Implement dashboard and reward-history APIs.
4. Implement payout queue in dry-run mode with idempotency and audit logs.
5. Integrate a BTC testnet node and testnet wallet.
6. Test duplicate requests, retries, reorg/finality handling, insufficient funds, invalid addresses, and signer failures.
7. Enable mainnet payouts only after independent security review and explicit operational approval.
