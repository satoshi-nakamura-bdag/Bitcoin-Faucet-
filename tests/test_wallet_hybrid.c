#include "btcF_wallet_hybrid.h"
#include "btcF_wallet_keys.h"
#include "btcF_post_quantum.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <openssl/crypto.h>

int main(void)
{
    static const uint8_t message[] = "BTCF wallet hybrid authorization test";
    static const uint8_t altered[] = "BTCF wallet hybrid altered message";
    uint8_t secp_private[32], secp_public[33];
    uint8_t pq_private[BTCF_PQ_PRIVATE_KEY_DER_MAX];
    uint8_t pq_public[BTCF_PQ_PUBLIC_KEY_DER_MAX];
    uint8_t envelope[BTCF_WALLET_HYBRID_SIGNATURE_MAX];
    size_t pq_private_size = 0u, pq_public_size = 0u, envelope_size = 0u;

    if (!btcF_pq_ml_dsa_65_available()) {
        (void)puts("ML-DSA-65 unavailable; wallet hybrid capability test skipped.");
        return 0;
    }

    assert(btcF_secp256k1_generate_private_key(secp_private));
    assert(btcF_secp256k1_public_key(secp_private, secp_public));
    assert(btcF_pq_ml_dsa_65_generate(
        pq_private, sizeof(pq_private), &pq_private_size,
        pq_public, sizeof(pq_public), &pq_public_size));
    assert(btcF_wallet_hybrid_sign(
        secp_private, pq_private, pq_private_size,
        message, sizeof(message) - 1u,
        envelope, sizeof(envelope), &envelope_size));
    assert(envelope_size > BTCF_WALLET_HYBRID_HEADER_SIZE);
    assert(btcF_wallet_hybrid_verify(
        secp_public, pq_public, pq_public_size,
        message, sizeof(message) - 1u, envelope, envelope_size));
    assert(!btcF_wallet_hybrid_verify(
        secp_public, pq_public, pq_public_size,
        altered, sizeof(altered) - 1u, envelope, envelope_size));

    envelope[10] = 0u;
    assert(!btcF_wallet_hybrid_verify(
        secp_public, pq_public, pq_public_size,
        message, sizeof(message) - 1u, envelope, envelope_size));

    OPENSSL_cleanse(secp_private, sizeof(secp_private));
    OPENSSL_cleanse(pq_private, sizeof(pq_private));
    OPENSSL_cleanse(envelope, sizeof(envelope));
    (void)puts("secp256k1 + ML-DSA-65 wallet hybrid tests passed.");
    return 0;
}
