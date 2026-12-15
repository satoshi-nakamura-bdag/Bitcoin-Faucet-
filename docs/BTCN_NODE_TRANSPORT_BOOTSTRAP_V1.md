# BTCN Node Transport Bootstrap V1

Status: experimental development milestone; not a complete node or network release.

## Included in this milestone

- A btcn_node executable with an explicit TCP listen port and outbound peer options.
- Concurrent inbound and outbound peer sessions, each handled in its own detached worker thread.
- Explicit network magic, chain ID, and genesis hash arguments. No Mainnet or Testnet identity is silently selected.
- BTCN P2P version handshake using the existing V1 frame and handshake primitives.
- Exact chain/genesis identity and protocol-version negotiation.
- A bounded in-memory remote-nonce replay cache.
- An optional TLS 1.2+ HTTPS health endpoint at GET /health for operator diagnostics only; Android Wallet and Miner do not use it.
- verack exchange and ping/pong response handling.
- Socket read/write timeouts and SIGINT/SIGTERM handling that interrupts the blocking P2P accept loop.

## Build

    cmake -S . -B build
    cmake --build build --parallel
    ctest --test-dir build --output-on-failure

## Run

    ./build/btcn_node --listen 19444 --network-magic 4254434e --chain-id <64-hex-character-chain-id> --genesis-hash <64-hex-character-genesis-hash> --connect 127.0.0.1:19445 --rpc-listen 18432 --tls-cert node.crt --tls-key node.key

The optional HTTPS endpoint serves GET /health for operator diagnostics only. It reports process availability; it is not part of peer discovery, app connectivity, synchronization, finality, balance, or participation. The Android Wallet and Miner now include direct TCP clients that use the V1 frame format, exchange version messages, verify network magic, chain ID, genesis hash, timestamp and nonce, complete verack, and answer ping/pong keepalives. The apps require the operator to supply the exact peer address and network identity; no centralized HTTPS server is used. The example ports and magic are local development examples only. Chain ID and genesis hash must be identical across peers and must be supplied explicitly. Do not use this executable with real funds or expose it as a public Mainnet node.

## Current limitations

This milestone is only a TCP transport bootstrap. It supports concurrent inbound sessions and outbound connection attempts to explicitly configured peers. It does dial explicitly configured outbound peers and accepts inbound peers. It does not yet discover peers, serve or synchronize headers/blocks/transactions, maintain a mempool, validate blocks against a persistent chainstate, or connect the BFT commit gate to a complete block-import pipeline. The nonce cache is process-local and is not a durable authenticated peer-identity system.

The Android client handshake does not yet implement peer discovery, multi-peer management, headers/blocks/transactions synchronization, BFT consensus, PoNP/VFH/VFD/VShare reward logic, wallet RPC, or Miner participation RPC. A successful handshake confirms only that a peer speaks the compatible protocol and presents the configured chain/genesis identifiers; it does not authenticate a real-world operator or prove that the peer's chain history is valid. No public Testnet deployment or Mainnet activation is claimed by this milestone. Those require subsequent protocol implementations and adversarial multi-node tests.
