#include "btcF_post_quantum.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    static const uint8_t message[] = "BTCF ML-DSA-65 self-test";
    static const uint8_t altered[] = "BTCF ML-DSA-65 altered";
    uint8_t private_key[BTCF_PQ_PRIVATE_KEY_DER_MAX];
    uint8_t public_key[BTCF_PQ_PUBLIC_KEY_DER_MAX];
    uint8_t signature[BTCF_PQ_SIGNATURE_MAX];
    size_t private_size = 0u, public_size = 0u, signature_size = 0u;

    if (!btcF_pq_ml_dsa_65_available()) {
        (void)puts("ML-DSA-65 provider unavailable; capability probe passed.");
        return 0;
    }

    assert(btcF_pq_ml_dsa_65_generate(
        private_key, sizeof(private_key), &private_size,
        public_key, sizeof(public_key), &public_size));
    assert(private_size > 0u && public_size > 0u);
    assert(btcF_pq_ml_dsa_65_sign(
        private_key, private_size, message, sizeof(message) - 1u,
        signature, sizeof(signature), &signature_size));
    assert(signature_size > 0u);
    assert(btcF_pq_ml_dsa_65_verify(
        public_key, public_size, message, sizeof(message) - 1u,
        signature, signature_size));
    assert(!btcF_pq_ml_dsa_65_verify(
        public_key, public_size, altered, sizeof(altered) - 1u,
        signature, signature_size));
    (void)puts("ML-DSA-65 keygen/sign/verify tests passed.");
    return 0;
}
