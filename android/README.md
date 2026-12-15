# BTCF Android Wallet (Development Build)

This is the first Android application shell around the repository's native C wallet manager. It uses the same secp256k1 key generation and scrypt/AES-256-GCM encrypted keystore implementation as the native wallet library.

## Current features

- Generate a new secp256k1 private key on-device.
- Create an encrypted local wallet file in Android's app-private no-backup directory.
- Unlock the wallet and derive its provisional Base58Check address.
- Change the wallet passphrase.\n- Import and explicitly reveal/export a WIF using the temporary development prefix 0x42; the UI warns that WIF is a full-control secret.
- Export and restore an encrypted wallet backup using Android's document picker; restore validates the passphrase before importing.
- No private key or WIF is sent to a server.
- The application requests no network permission.

## Explicit development-only status

BTCF Mainnet/Testnet network parameters are not finalized. This app currently uses address version byte `0x42` solely to exercise local key and address derivation. It is not an official BTCF address prefix. WIF export is disabled because the official BTCF WIF prefix has not been approved. The app does not connect to a node and does not provide balance, transaction construction, send, receive, or synchronization features. WIF import/export in this development build uses temporary version byte 0x42 and is not compatible with a future official BTCF WIF prefix. Do not use it to store funds.

The app is currently built for `arm64-v8a`, matching modern 64-bit Android devices. Android Keystore/hardware-backed key protection, audited backup/recovery, biometric gating, and independent security review remain outstanding.

## Build

The CI workflow builds OpenSSL 3.5.5 for Android arm64, then builds the APK with the Android NDK:

```sh
cd android
gradle assembleDebug -PopensslRootDir=/absolute/path/to/android-openssl-arm64
```

The OpenSSL prefix must contain `include/openssl/evp.h` and `lib/libcrypto.a`.
