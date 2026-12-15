# BTCN Node Transport Bootstrap V1

Status: experimental Testnet V1 P2P transport milestone. This is not a complete validating node, public consensus-capable Testnet, or Mainnet release.

## BTCN native always-on core service

The repository now packages its own Linux service unit at `deploy/native/btcn-network.service`. It runs the repository-built `btcn_network_server` as a persistent system service, restarts it after process failure, listens on the compiled BTCN Testnet V1 P2P port, and persists the experimental header store. See [BTCN Native Core Hosting V1](../deploy/native/README.md).

This is BTCN's own node software, not an Oracle/cloud-provider dependency and not a centralized consensus server. A deployed service still requires a Linux host controlled by the operator, network reachability, and a configured peer list if outbound peering is required. The repository and CI cannot prove that an external host is currently running.

## Included

- `btcn_node` and `btcn_network_server` are built from the same node implementation.
- Inbound TCP peers and outbound peers loaded from a bounded local `--peers-file` registry or explicit `--connect` arguments.
- Peer registry entries are operator-provided `HOST:PORT` endpoints; they are not discovered or authenticated by a central service.
- Each peer session is handled by a worker thread; inbound worker creation is bounded to 64 concurrent sessions and configured outbound peers to 16.
- Outbound TCP connection attempts use nonblocking sockets with a bounded connection wait. Configured peers are retried after disconnect.
- Compiled Testnet V1 identity; operators do not supply network magic, chain ID, or genesis hash as command-line overrides.
- P2P version handshake checks network magic, negotiated protocol version, chain ID, genesis hash, timestamp skew, and a bounded process-local nonce replay cache.
- A `verack` exchange completes the transport handshake.
- Established sessions answer `ping` with a matching `pong`.
- Optional TLS 1.2+ HTTPS `GET /health` is an operator diagnostic endpoint only.

## Testnet V1 identity

- Network magic: `42544354`
- P2P port: `19444`
- Protocol version: `2`
- Genesis hash: `b56ba9ee09f2f05318b822d75ac4650ac6e11bfbf583242bccc4e6a0accbcebb`
- Chain ID: `50ab5b32f3d1cdb39f02cb88dd2514f532e0803ef4a524ca22f1df37ea2a4ea9`

## Build and run

```sh
cmake -S . -B build
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/btcn_network_server --listen 19444 --headers-file ./btcn-testnet-headers.dat
```

For outbound peering, pass `--connect HOST:19444` or `--peers-file FILE`. The optional HTTPS health endpoint requires a certificate and matching private key. Health reports process availability only; it is not peer discovery, wallet RPC, a balance source, transaction service, synchronization API, consensus endpoint, or participation API.

## What CI proves

The P2P integration test starts independent local node processes, seeds one node with the Testnet genesis plus linked headers, connects another node directly over TCP, and verifies the second node persistently imports the headers through live `getheaders`/`headers` exchange. It checks peer handshakes and optional HTTPS health. The C CI matrix compiles with GCC and Clang in Release and sanitizer profiles.

The Android workflow builds and verifies both arm64 Debug APKs. It does not prove that the Android Activities initiate a live peer connection.

A passing local test does not prove public-internet reachability, block validation, transactions, fork choice/reorganizations, BFT finality, PoNP rewards, or a running public node.

## Remaining limitations

- No live `getaddr`/`addr` peer discovery, peer database, or public seed list is wired into the node.
- The header store accepts a linear extension; it does not implement consensus validation, competing-chain selection, or reorganization.
- No complete block-import pipeline, persistent validated chainstate, mempool, transaction relay, or wallet RPC.
- The BFT commit gate is not integrated into a complete block validation/import pipeline.
- PoNP participation attribution and reward accounting are not active.
- Android Wallet and Miner have P2P client code, but their current Activity screens do not invoke it; automatic connection and app-side peer discovery are not active.
- Handshake identity fields are not cryptographic authentication of a real-world peer operator or proof of valid chain history.
- Phones behind NAT/carrier networks may be unable to accept inbound internet peers; outbound connectivity is the expected mobile model.

Do not use this experimental build for real funds, public reward promises, or Mainnet operation.
