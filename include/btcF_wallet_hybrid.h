#ifndef BTCF_WALLET_HYBRID_H
#define BTCF_WALLET_HYBRID_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define BTCF_WALLET_HYBRID_HEADER_SIZE 20u
#define BTCF_WALLET_HYBRID_SIGNATURE_MAX (BTCF_WALLET_HYBRID_HEADER_SIZE + 72u + 4096u)

/*
 * Experimental wallet authorization envelope.
 * Requires BOTH secp256k1/WIF and ML-DSA-65 signatures.
 * This is not a transaction wire format or an activated consensus rule.
 */
bool btcF_wallet_hybrid_sign(
    const uint8_t secp256k1_private_key[32],
    const uint8_t *ml_dsa_private_der, size_t ml_dsa_private_der_size,
    const uint8_t *message, size_t message_size,
    uint8_t *envelope, size_t envelope_capacity, size_t *envelope_size);

bool btcF_wallet_hybrid_verify(
    const uint8_t secp256k1_public_key[33],
    const uint8_t *ml_dsa_public_der, size_t ml_dsa_public_der_size,
    const uint8_t *message, size_t message_size,
    const uint8_t *envelope, size_t envelope_size);

#ifdef __cplusplus
}
#endif
#endif
