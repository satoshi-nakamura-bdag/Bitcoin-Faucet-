# BTCN Mobile Node Health API V1

Status: proposed integration contract; no production node endpoint is currently published.

## Health endpoint

Each trusted Bitcoin Network node used by the Wallet and Miner apps must expose an HTTPS endpoint:

`GET /health`

Successful response:

```json
{
  "status": "ok",
  "network": "BTCN",
  "protocol_version": "2"
}
```

The apps may display a green Connected indicator only when:
- TLS certificate validation succeeds;
- HTTP status is 200;
- the JSON body has `status = "ok"`;
- the JSON body has `network = "BTCN"`.

All other results, including timeout, invalid JSON, TLS errors, or a different network identifier, must display red Disconnected. A successful health check confirms node endpoint reachability only; it does not prove wallet synchronization, consensus finality, mining eligibility, or reward availability.

## Reward wallet address

The Miner app stores only the user's public BTCN receiving address in app-private preferences. It must never request or store a private key, WIF, seed phrase, or recovery phrase. The current address format is not finalized, so client-side format validation and network-side reward registration remain disabled until the canonical BTCN address specification and authenticated RPC are available.

## Reward and mining data

The Miner must not fabricate VFH/s, VFD, VShare, accepted events, attributed blocks, or rewards. Those values require authenticated, canonical node RPC responses and consensus implementation. A green health indicator alone must not enable reward claims.

## BEP-20 deposits

USDT-BEP20 and BTC-BEP20 deposits require a separately audited BNB Smart Chain deposit service, canonical token contract allowlist, per-user deposit-address assignment, chain confirmation tracking, replay-safe crediting, and reconciliation. BTC-BEP20 is a token representation on BNB Smart Chain and is not native BTC. Until these services are deployed and verified, the apps must not display deposit addresses or claim deposits are enabled.
