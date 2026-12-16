#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"

WALLET_ACTIVITY="$ROOT/android/app/src/main/java/org/bitcoinfaucet/wallet/MainActivity.kt"
MINER_ACTIVITY="$ROOT/android/miner/src/main/java/org/bitcoinnetwork/miner/MainActivity.kt"
WALLET_SERVICE="$ROOT/android/app/src/main/java/org/bitcoinfaucet/wallet/BitcoinNetworkNodeService.kt"
MINER_SERVICE="$ROOT/android/miner/src/main/java/org/bitcoinnetwork/miner/BitcoinNetworkNodeService.kt"

for activity in "$WALLET_ACTIVITY" "$MINER_ACTIVITY"; do
  grep -q 'AUTOMATIC INTERNET PEER DISCOVERY' "$activity"
  grep -q 'private val reconnectRunnable' "$activity"
  grep -q 'private val bootstrapDiscoveryRunnable' "$activity"
  grep -q 'File(filesDir, "btcn-peers.conf")' "$activity"
  grep -q 'BtcnP2PClient.connect' "$activity"

done

for service in "$WALLET_SERVICE" "$MINER_SERVICE"; do
  test -s "$service"
  grep -q 'BOOTSTRAP_URL' "$service"
  grep -q 'downloadBootstrapPeers(peersFile)' "$service"
  grep -q 'nativeStartNode(filesDir.absolutePath, 19444, peersFile.absolutePath)' "$service"
  grep -q 'nativeStopNode()' "$service"
  grep -q 'TCP port 19444' "$service" || grep -q 'Discovering BTCN peers over the Internet' "$service"
done

for app in app miner; do
  APP_ROOT="$ROOT/android/$app/src/main"
  JNI="$APP_ROOT/cpp/native_node_jni.c"
  grep -R -q 'startForegroundService(Intent(this, BitcoinNetworkNodeService::class.java))' "$APP_ROOT/java"
  grep -q 'android.permission.INTERNET' "$APP_ROOT/AndroidManifest.xml"
  grep -q 'foregroundServiceType="specialUse"' "$APP_ROOT/AndroidManifest.xml"
  grep -q 'btcn_node_runtime SHARED' "$APP_ROOT/cpp/CMakeLists.txt"
  grep -q -- '--peers-file' "$JNI"
  grep -q 'btcn_node_run(11, argv)' "$JNI"
  grep -q -- '--peer-book-file' "$JNI"
  grep -q 'btcn-testnet-peerbook.dat' "$JNI"
done

test -s "$ROOT/seeds/testnet-v1.txt"
echo "Android automatic HTTPS bootstrap, native outbound peer dialing, foreground service, and manifest wiring checks passed."
