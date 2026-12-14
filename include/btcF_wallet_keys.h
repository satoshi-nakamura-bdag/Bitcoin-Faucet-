#ifndef BTCF_WALLET_KEYS_H
#define BTCF_WALLET_KEYS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define BTCF_SECP256K1_PRIVATE_KEY_SIZE 32u
#define BTCF_SECP256K1_COMPRESSED_PUBLIC_KEY_SIZE 33u
#define BTCF_WIF_MAX_LENGTH 64u
#define BTCF_WIF_BUFFER_SIZE (BTCF_WIF_MAX_LENGTH + 1u)

/* Generate a valid secp256k1 private scalar using the OpenSSL CSPRNG. */
bool btcF_secp256k1_generate_private_key(
    uint8_t private_key[BTCF_SECP256K1_PRIVATE_KEY_SIZE]);

/* Derive a compressed SEC1 public key from a valid 32-byte private scalar. */
bool btcF_secp256k1_public_key(
    const uint8_t private_key[BTCF_SECP256K1_PRIVATE_KEY_SIZE],
    uint8_t public_key[BTCF_SECP256K1_COMPRESSED_PUBLIC_KEY_SIZE]);

#define BTCF_SECP256K1_DER_SIGNATURE_MAX_SIZE 72u

/* Sign a 32-byte digest. Signature output is canonical DER with low-S. */
bool btcF_secp256k1_sign_digest(
    const uint8_t private_key[BTCF_SECP256K1_PRIVATE_KEY_SIZE],
    const uint8_t digest[32],
    uint8_t *signature,
    size_t *signature_size);

/* Verify canonical DER and reject high-S signatures. */
bool btcF_secp256k1_verify_digest(
    const uint8_t public_key[BTCF_SECP256K1_COMPRESSED_PUBLIC_KEY_SIZE],
    const uint8_t digest[32],
    const uint8_t *signature,
    size_t signature_size);

/* Encode/decode compressed-key WIF using an explicitly supplied network byte.
 * The caller must supply the configured BTCF network version; no prefix is
 * selected implicitly by this library.
 */
bool btcF_wif_encode(
    const uint8_t private_key[BTCF_SECP256K1_PRIVATE_KEY_SIZE],
    uint8_t network_version,
    char *output,
    size_t output_size);

bool btcF_wif_decode(
    const char *wif,
    uint8_t expected_network_version,
    uint8_t private_key[BTCF_SECP256K1_PRIVATE_KEY_SIZE]);

#define BTCF_ADDRESS_HASH_SIZE 20u
#define BTCF_ADDRESS_MAX_LENGTH 64u
#define BTCF_ADDRESS_BUFFER_SIZE (BTCF_ADDRESS_MAX_LENGTH + 1u)

/* Base58Check P2PKH-style address using a caller-selected network version.
 * This is a provisional address encoding; network version bytes and locking
 * script consensus rules must be selected by protocol governance.
 */
bool btcF_address_from_public_key(
    const uint8_t public_key[BTCF_SECP256K1_COMPRESSED_PUBLIC_KEY_SIZE],
    uint8_t network_version,
    char *address,
    size_t address_size);

bool btcF_address_decode(
    const char *address,
    uint8_t expected_network_version,
    uint8_t public_key_hash[BTCF_ADDRESS_HASH_SIZE]);

#define BTCF_WALLET_KEYSTORE_SIZE 81u
#define BTCF_WALLET_PASSPHRASE_MIN_SIZE 12u

/* Encrypt a valid 32-byte secp256k1 private key using scrypt + AES-256-GCM.
 * Output is a versioned binary keystore blob; caller must persist it securely.
 */
bool btcF_wallet_keystore_encrypt(
    const uint8_t private_key[BTCF_SECP256K1_PRIVATE_KEY_SIZE],
    const char *passphrase,
    size_t passphrase_size,
    uint8_t output[BTCF_WALLET_KEYSTORE_SIZE]);

/* Decrypt and validate a version-1 keystore blob into caller-owned memory. */
bool btcF_wallet_keystore_decrypt(
    const uint8_t keystore[BTCF_WALLET_KEYSTORE_SIZE],
    const char *passphrase,
    size_t passphrase_size,
    uint8_t private_key[BTCF_SECP256K1_PRIVATE_KEY_SIZE]);

/* Save/load an encrypted version-1 keystore file. Save uses owner-only
 * permissions and same-directory atomic replacement on POSIX platforms.
 */
bool btcF_wallet_keystore_save_file(
    const uint8_t private_key[BTCF_SECP256K1_PRIVATE_KEY_SIZE],
    const char *passphrase,
    size_t passphrase_size,
    const char *path);

bool btcF_wallet_keystore_load_file(
    const char *path,
    const char *passphrase,
    size_t passphrase_size,
    uint8_t private_key[BTCF_SECP256K1_PRIVATE_KEY_SIZE]);

/* Clear caller-owned secret memory with OpenSSL's non-optimizable cleanse. */
void btcF_wallet_secure_clear(void *memory, size_t memory_size);

#ifdef __cplusplus
}
#endif

#endif
