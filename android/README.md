# BTCN Android Wallet and Miner

The repository contains two separate Android applications:

- Wallet: local key/address development flow and wallet UI.
- Miner: device catalogue and the proposed V-SHA256 participation UI.

Both manifests request Android INTERNET permission. Both applications contain a BTCN Testnet V1 P2P client implementation with version/chain/genesis handshake checks, verack, ping/pong, and bounded handling of lightweight getheaders requests.

## Current connection status

The current APK build is successful, but the applications are **not yet automatically connected to the BTCN network**. The P2P client exists in source, but the current Activity screens do not invoke its connect method, there is no embedded/working public bootstrap peer list, and there is no live peer-discovery flow. Do not interpret a successful APK build as a successful network connection.

The node side currently provides direct TCP P2P handshake and bounded linear header exchange only. Wallet balance/synchronization, transaction broadcast, Miner authenticated participation submission, and reward reporting are not active. The Miner must not display estimated participation as accepted network rewards.

## Network identity

Testnet V1 identity is compiled into the applications and node. Users must not enter or change network magic, chain ID, genesis hash, or P2P port manually.

- Protocol: 2
- Network magic: `42544354`
- P2P port: `19444`
- Genesis: `b56ba9ee09f2f05318b822d75ac4650ac6e11bfbf583242bccc4e6a0accbcebb`
- Chain ID: `50ab5b32f3d1cdb39f02cb88dd2514f532e0803ef4a524ca22f1df37ea2a4ea9`

## Build

The GitHub Actions workflow builds both arm64 Debug APKs. The Wallet build compiles OpenSSL 3.5.5 for Android arm64 before Gradle packaging. Artifacts are temporary CI outputs, not production-signed releases.

```sh
cd android
gradle assembleDebug -PopensslRootDir=/absolute/path/to/android-openssl-arm64
gradle :miner:assembleDebug
```

Do not use these development builds to store real funds. Official address/WIF prefixes, production key protection, transaction validation, wallet RPC, peer discovery, and independent security review remain unfinished.
