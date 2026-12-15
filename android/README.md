# Bitcoin Network Android Apps

The Wallet and Miner are separate Android applications for BTCN Testnet V1.

## P2P connection

Both apps accept an operator-provided BTCN node hostname/IP and TCP port (default 19444), persist the peer locally, and attempt to reconnect on later launches. They perform the existing P2P v2 version/verack handshake and verify network magic, protocol compatibility, chain ID, genesis hash, timestamp, and peer nonce. They maintain the connection with ping/pong keepalives and display the verified connection or disconnect error.

Use **SET / CONNECT BTCN NODE** and enter a real reachable BTCN Testnet V1 node. Do not enter an HTTPS website URL. The network identity is compiled into the apps:

- Network magic: `42544354`
- P2P TCP port: `19444`
- Protocol: `2`
- Genesis: `b56ba9ee09f2f05318b822d75ac4650ac6e11bfbf583242bccc4e6a0accbcebb`
- Chain ID: `50ab5b32f3d1cdb39f02cb88dd2514f532e0803ef4a524ca22f1df37ea2a4ea9`

No public bootstrap peer or automatic peer-discovery service is currently published. The apps do not invent a node address. A connection succeeds only after an operator deploys the BTCN native P2P node and supplies its reachable address.

## Important limitations

A successful P2P handshake confirms reachability and matching Testnet identity only. It does **not** mean that the Wallet has synchronized balances or can broadcast transactions, or that the Miner is authorized to participate in PoNP or earn rewards. Full block/transaction synchronization, authenticated participation, reward accounting, and consensus activation remain separate protocol milestones.

Wallet keys remain local to the Wallet app; the Miner stores only its public reward address. Never enter or share private keys or recovery phrases in the Miner.

## Build

GitHub Actions builds arm64 Debug APKs for both apps. These are development artifacts, not production-signed releases.
