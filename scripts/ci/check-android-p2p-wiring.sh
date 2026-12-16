#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
MINER="$ROOT/android/miner/src/main/java/org/bitcoinnetwork/miner/MainActivity.kt"
WALLET="$ROOT/android/app/src/main/java/org/bitcoinfaucet/wallet/MainActivity.kt"
for file in "$MINER" "$WALLET"; do
  grep -q 'BtcnP2PClient.connect(host, port, networkMagic, chainId, genesisHash)' "$file"
  grep -q 'btcn_peer_host' "$file"
  grep -q 'btcn_peer_port' "$file"
  grep -q 'PEER HANDSHAKE VERIFIED' "$file"
  ! grep -q 'startsWith("CONNECTED")' "$file"
  grep -q 'reconnectRunnable' "$file"
  grep -q 'postDelayed(reconnectRunnable, reconnectDelayMs)' "$file"
done
echo "Android P2P wiring and handshake-status checks passed."
