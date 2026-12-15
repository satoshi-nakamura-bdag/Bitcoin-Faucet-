#ifndef BTCF_POST_QUANTUM_H
#define BTCF_POST_QUANTUM_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define BTCF_PQ_ALGORITHM_ML_DSA_65 "ML-DSA-65"
#define BTCF_PQ_PRIVATE_KEY_DER_MAX 8192u
#define BTCF_PQ_PUBLIC_KEY_DER_MAX 4096u
#define BTCF_PQ_SIGNATURE_MAX 4096u

/*
 * Runtime capability probe. Returns true only when the active OpenSSL
 * provider exposes the standardized ML-DSA-65 implementation.
 */
bool btcF_pq_ml_dsa_65_available(void);

/*
 * Generate an ML-DSA-65 key pair and export keys as DER.
 * Output lengths are set on success. Private DER is secret material:
 * callers must protect and cleanse it.
 */
bool btcF_pq_ml_dsa_65_generate(
    uint8_t *private_key_der, size_t private_key_capacity,
    size_t *private_key_size,
    uint8_t *public_key_der, size_t public_key_capacity,
    size_t *public_key_size);

/* Sign and verify arbitrary messages using DER-encoded ML-DSA-65 keys. */
bool btcF_pq_ml_dsa_65_sign(
    const uint8_t *private_key_der, size_t private_key_size,
    const uint8_t *message, size_t message_size,
    uint8_t *signature, size_t signature_capacity,
    size_t *signature_size);

bool btcF_pq_ml_dsa_65_verify(
    const uint8_t *public_key_der, size_t public_key_size,
    const uint8_t *message, size_t message_size,
    const uint8_t *signature, size_t signature_size);

#ifdef __cplusplus
}
#endif

#endif
