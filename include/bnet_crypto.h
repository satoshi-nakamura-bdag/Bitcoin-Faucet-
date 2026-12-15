#ifndef BNET_CRYPTO_H
#define BNET_CRYPTO_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define BNET_CRYPTO_SEED_SIZE 32u
#define BNET_CRYPTO_PUBLIC_KEY_SIZE 32u
#define BNET_CRYPTO_SIGNATURE_SIZE 64u

/*
 * Derive an Ed25519 public key from a 32-byte private seed.
 * The seed is caller-owned and is never retained by this library.
 */
bool bnet_ed25519_public_key(
    const uint8_t seed[BNET_CRYPTO_SEED_SIZE],
    uint8_t public_key[BNET_CRYPTO_PUBLIC_KEY_SIZE]);

/* Sign an arbitrary byte string using a caller-owned 32-byte seed. */
bool bnet_ed25519_sign(
    const uint8_t seed[BNET_CRYPTO_SEED_SIZE],
    const uint8_t *message,
    size_t message_size,
    uint8_t signature[BNET_CRYPTO_SIGNATURE_SIZE]);

/* Verify an Ed25519 signature. Empty messages are permitted. */
bool bnet_ed25519_verify(
    const uint8_t public_key[BNET_CRYPTO_PUBLIC_KEY_SIZE],
    const uint8_t *message,
    size_t message_size,
    const uint8_t signature[BNET_CRYPTO_SIGNATURE_SIZE]);

#ifdef __cplusplus
}
#endif

#endif
