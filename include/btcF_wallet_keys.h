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

/* Clear caller-owned secret memory with OpenSSL's non-optimizable cleanse. */
void btcF_wallet_secure_clear(void *memory, size_t memory_size);

#ifdef __cplusplus
}
#endif

#endif
