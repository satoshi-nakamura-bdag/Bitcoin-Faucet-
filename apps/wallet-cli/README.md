# BTCF Wallet CLI

The repository includes an interactive local wallet command-line application built on the BTCF secp256k1 and encrypted-keystore library.

## Build

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target btcF_wallet_cli --parallel
```

OpenSSL 3 development headers and libraries are required.

## Create a wallet

```sh
./build/btcF_wallet_cli create ./btcf-wallet.dat <address-version-hex>
```

The passphrase is read interactively with terminal echo disabled and must contain at least 12 characters. The application asks for confirmation. The encrypted wallet file is created locally with restrictive permissions.

## Display the wallet address

```sh
./build/btcF_wallet_cli address ./btcf-wallet.dat <address-version-hex>
```

The passphrase is read interactively and is never accepted as a command-line argument.

## Network parameters are intentionally not guessed

The address version is an explicit hexadecimal byte. For example, `00` is used only by the Bitcoin mainnet test vector; it is **not** an approved BTCF Mainnet prefix. BTCF Mainnet and Testnet address/WIF version bytes remain unset. Do not use arbitrary prefixes to receive real BTCF funds.

## Current limitations

- This is a first local CLI milestone, not the Android application.
- The current address encoder is a parameterized P2PKH-style prototype; BTCF locking-script and transaction-signing rules are not finalized.
- The CLI does not connect to a node, query balances, construct/broadcast transactions, or synchronize chain data.
- WIF import/export is deliberately not exposed through shell arguments because process listings and shell history can leak secrets. The underlying library API remains available for a future secure in-app import/export flow with explicit confirmation.
- This CLI has not undergone an independent security audit and must not be treated as production custody software.
