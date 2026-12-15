# BTCN Mobile Node Health API V1

Status: experimental integration contract. The btcn_node executable now implements the HTTPS /health response when an operator supplies a TLS certificate and private key. No public production node endpoint is currently deployed.

## Health endpoint

The experimental node may expose the following HTTPS endpoint when explicitly enabled with --rpc-listen, --tls-cert, and --tls-key:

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

All other results, including timeout, invalid JSON, TLS errors, or a different network identifier, must display red Disconnected. A successful health check confirms that the configured node process can serve the BTCN HTTPS health route only; it does not prove peer connectivity, chain synchronization, wallet synchronization, consensus finality, mining eligibility, or reward availability.

## Reward wallet address

The Miner app stores only the user's public BTCN receiving address in app-private preferences. It must never request or store a private key, WIF, seed phrase, or recovery phrase. The current address format is not finalized, so client-side format validation and network-side reward registration remain disabled until the canonical BTCN address specification and authenticated RPC are available.

## Reward and mining data

The Miner must not fabricate VFH/s, VFD, VShare, accepted events, attributed blocks, or rewards. Those values require authenticated, canonical node RPC responses and consensus implementation. A green health indicator alone must not enable reward claims.

## BEP-20 deposits

The app must preserve the deposit-network names exactly as selected: USDT-BEP20 and BTC-BEP20. BTC-BEP20 is treated here as the user's chosen deposit-network label; the app must not silently rename it to BTCB or infer a different asset. Before enabling deposits, the integration must obtain the supported asset identifier and canonical token contract directly from the selected deposit provider, then enforce a contract allowlist, per-user deposit-address assignment, chain confirmation tracking, replay-safe crediting, and reconciliation. Until these services are deployed and verified, the apps must not display deposit addresses or claim deposits are enabled.
