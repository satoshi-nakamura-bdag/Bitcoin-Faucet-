# BTCN Node Transport Bootstrap V1

Status: experimental development milestone; not a complete node or network release.

## Included in this milestone

- A btcn_node executable with an explicit TCP listen port and outbound peer options.
- Concurrent inbound and outbound peer sessions, each handled in its own detached worker thread.
- Explicit network magic, chain ID, and genesis hash arguments. No Mainnet or Testnet identity is silently selected.
- BTCN P2P version handshake using the existing V1 frame and handshake primitives.
- Exact chain/genesis identity and protocol-version negotiation.
- A bounded in-memory remote-nonce replay cache.
- An optional TLS 1.2+ HTTPS health endpoint at GET /health, enabled only when the operator supplies a certificate and private key.
- verack exchange and ping/pong response handling.
- Socket read/write timeouts and SIGINT/SIGTERM handling that interrupts the blocking P2P accept loop.

## Build

    cmake -S . -B build
    cmake --build build --parallel
    ctest --test-dir build --output-on-failure

## Run

    ./build/btcn_node --listen 19444 --network-magic 4254434e --chain-id <64-hex-character-chain-id> --genesis-hash <64-hex-character-genesis-hash> --connect 127.0.0.1:19445 --rpc-listen 18432 --tls-cert node.crt --tls-key node.key

The optional HTTPS endpoint serves GET /health with the BTCN identity contract used by the mobile apps. It reports process/network endpoint availability only; it does not report synchronization, finality, balance, or participation. The example ports and magic are local development examples only. Chain ID and genesis hash must be identical across peers and must be supplied explicitly. Do not use this executable with real funds or expose it as a public Mainnet node.

## Current limitations

This milestone is only a TCP transport bootstrap. It supports concurrent inbound sessions and outbound connection attempts to explicitly configured peers. It does dial explicitly configured outbound peers and accepts inbound peers. It does not yet discover peers, serve or synchronize headers/blocks/transactions, maintain a mempool, validate blocks against a persistent chainstate, or connect the BFT commit gate to a complete block-import pipeline. The nonce cache is process-local and is not a durable authenticated peer-identity system.

No BFT consensus, PoNP/VFH/VFD/VShare reward logic, wallet RPC, Miner participation RPC, Testnet deployment, or Mainnet activation is claimed by this milestone. Those require subsequent protocol implementations and adversarial multi-node tests.
