#ifndef BTCF_WALLET_H
#define BTCF_WALLET_H

#include "btcF_wallet_keys.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Create an encrypted local wallet file and return its derived address.
 * Network version bytes are mandatory caller-supplied parameters; this API
 * does not select BTCF Mainnet or Testnet prefixes.
 */
bool btcF_wallet_create_file(
    const char *path,
    const char *passphrase,
    size_t passphrase_size,
    uint8_t address_version,
    char *address,
    size_t address_size);

/* Import a compressed secp256k1 WIF into a new encrypted wallet file. */
bool btcF_wallet_import_wif_file(
    const char *wif,
    uint8_t expected_wif_version,
    const char *path,
    const char *passphrase,
    size_t passphrase_size,
    uint8_t address_version,
    char *address,
    size_t address_size);

/* Derive the wallet address from an encrypted local wallet file. */
bool btcF_wallet_get_address_file(
    const char *path,
    const char *passphrase,
    size_t passphrase_size,
    uint8_t address_version,
    char *address,
    size_t address_size);

/* Re-encrypt the same wallet key under a new passphrase and atomically replace
 * the encrypted file. The old file remains intact if validation or writing fails.
 */
bool btcF_wallet_change_passphrase_file(
    const char *path,
    const char *current_passphrase,
    size_t current_passphrase_size,
    const char *new_passphrase,
    size_t new_passphrase_size);

/* Export WIF only when explicitly requested by the caller. The caller must
 * protect the returned plaintext secret and clear the output buffer.
 */
bool btcF_wallet_export_wif_file(
    const char *path,
    const char *passphrase,
    size_t passphrase_size,
    uint8_t wif_version,
    char *wif,
    size_t wif_size);

#ifdef __cplusplus
}
#endif

#endif
