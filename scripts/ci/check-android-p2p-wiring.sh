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

WALLET_SERVICE="$ROOT/android/app/src/main/java/org/bitcoinfaucet/wallet/BitcoinNetworkNodeService.kt"
MINER_SERVICE="$ROOT/android/miner/src/main/java/org/bitcoinnetwork/miner/BitcoinNetworkNodeService.kt"
for service in "$WALLET_SERVICE" "$MINER_SERVICE"; do
  test -s "$service"
  grep -q 'nativeStartNode(filesDir.absolutePath, 19444)' "$service"
  grep -q 'nativeStopNode()' "$service"
done

for app in app miner; do
  APP_ROOT="$ROOT/android/$app/src/main"
  grep -R -q 'startForegroundService(Intent(this, BitcoinNetworkNodeService::class.java))' "$APP_ROOT/java"
  grep -q 'foregroundServiceType="specialUse"' "$APP_ROOT/AndroidManifest.xml"
  grep -q 'btcn_node_runtime SHARED' "$APP_ROOT/cpp/CMakeLists.txt"
  grep -q 'btcn_node_run(5, argv)' "$APP_ROOT/cpp/native_node_jni.c"
done

echo "Android P2P client, JNI node runtime, foreground service, and manifest wiring checks passed."
