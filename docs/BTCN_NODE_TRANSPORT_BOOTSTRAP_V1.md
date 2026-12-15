# BTCN Node Transport Bootstrap V1

Status: experimental Testnet V1 transport milestone. This is not a complete node, public Testnet, or Mainnet release.

## Included

- `btcn_node` accepts inbound TCP peers and can dial outbound peers loaded from a bounded local `--peers-file` registry or explicit `--connect` arguments.
- Peer registry entries are operator-provided `HOST:PORT` endpoints; they are not discovered or authenticated by a central service.
- Each peer session is handled by a worker thread; inbound worker creation is
  bounded to 64 concurrent sessions and configured outbound peers are bounded
  to 16.
- Outbound TCP connection attempts use nonblocking sockets with a bounded
  connection wait. On shutdown, active peer sockets are interrupted and the
  node waits for detached peer workers before releasing the shared header store.
- The node uses the repository's compiled Testnet V1 identity from `btcn_testnet_v1.h`; operators do not supply network magic, chain ID, or genesis hash as command-line overrides.
- P2P version handshake checks network magic, negotiated protocol version, chain ID, genesis hash, timestamp skew, and a bounded process-local nonce replay cache.
- A `verack` exchange completes the transport handshake.
- Established sessions answer `ping` with a matching `pong`; other unsupported message types terminate the session.
- Optional TLS 1.2+ HTTPS `GET /health` is an operator diagnostic endpoint only.

## Testnet V1 identity

The identity is defined in the source-controlled Testnet V1 identity header and must remain byte-for-byte consistent across compatible nodes and clients. The current documented values are:

- Network magic: `42544354`
- P2P port: `19444`
- Protocol version: `2`
- Genesis hash: `b56ba9ee09f2f05318b822d75ac4650ac6e11bfbf583242bccc4e6a0accbcebb`
- Chain ID: `50ab5b32f3d1cdb39f02cb88dd2514f532e0803ef4a524ca22f1df37ea2a4ea9`

Do not copy these Testnet values into a Mainnet configuration. A separate reviewed Mainnet identity and genesis definition are required before Mainnet work can begin.

## Build

    cmake -S . -B build
    cmake --build build --parallel
    ctest --test-dir build --output-on-failure

## Run

Start a Testnet V1 node with the compiled identity:

    ./build/btcn_node --listen 19444

Connect it to a known, independently operated Testnet V1 peer:

    ./build/btcn_node --listen 19445 --connect <peer-host>:19444

Optional HTTPS diagnostics require a certificate and matching private key:

    ./build/btcn_node --listen 19444 --rpc-listen 18432 --tls-cert node.crt --tls-key node.key

The health endpoint reports process availability only. It is not a peer-discovery service, wallet RPC, balance source, transaction service, synchronization API, consensus endpoint, or participation API. Do not expose a node as a public peer unless its operator has reviewed its network exposure and runtime configuration.

## What the current CI proves

The P2P integration test starts two independent node processes. It seeds one node with the Testnet genesis plus two linked headers, starts the second with an empty header store, connects the second node directly to the first over TCP, and verifies that the second node persistently imports both headers through the live `getheaders`/`headers` exchange. It also checks both peer handshakes and the optional HTTPS health endpoint. The C CI matrix compiles the code and runs the complete CTest suite.

A passing test proves local direct-P2P transport and this limited header-transfer path. Header linkage is not consensus validation. It does not prove block download/validation, transactions, fork choice/reorganizations, BFT finality, PoNP rewards, or public-internet reachability.

## Current limitations and required next work

- No peer discovery is wired into the node. Outbound connections still require an explicitly configured peer in `--peers-file` or `--connect`. The registry is local operator configuration, not live `getaddr`/`addr` discovery. No public seed peers are published or assumed.
- The peer-discovery V1 address codec is a bounded serialization primitive; it is not yet a live `getaddr`/`addr` exchange, peer database, gossip system, or automatic dialer.
- The node now serves and requests bounded `getheaders`/ `headers` batches and persists a linear header extension. This is header transport only: it does not validate consensus rules, select/reorganize competing chains, download blocks, or establish canonical finality.
- There is no complete block-import pipeline, persistent validated chainstate, mempool, transaction relay, or wallet RPC.
- The BFT commit gate is not yet integrated into a complete block validation/import pipeline. PoNP participation attribution and reward accounting are not active.
- Android Wallet and Miner clients can perform the V1 transport handshake, but do not yet provide peer discovery, multi-peer management, synchronization, wallet RPC, or authenticated participation.
- The handshake checks protocol and chain identity fields but does not cryptographically authenticate a real-world peer operator or establish that the peer's chain history is valid.
- A phone behind NAT or a mobile carrier network may be unable to accept inbound internet peers; outbound connectivity must not be presented as proof of inbound reachability.

Do not use this experimental build for real funds, public reward promises, or Mainnet operation. Mainnet requires a separately reviewed identity/genesis, complete validation and synchronization, integrated finality, adversarial multi-node testing, and a security review.
