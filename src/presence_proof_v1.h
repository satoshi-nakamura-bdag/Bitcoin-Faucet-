#ifndef BTCN_PRESENCE_PROOF_V1_H
#define BTCN_PRESENCE_PROOF_V1_H
#include "../include/btcF_post_quantum.h"
#include <openssl/evp.h>
#include <string.h>

/* Registered device key must be obtained from authenticated ledger state.
 * Registration and hardware attestation are separate admission checks. */
static inline bool btcn_presence_proof_verify(
    const uint8_t chain_id[32], uint64_t epoch,
    const uint8_t device_id[32], const uint8_t reward_address[32],
    const uint8_t *registered_key, size_t key_size,
    const uint8_t *signature, size_t signature_size)
{
    if (!chain_id || !device_id || !reward_address || !registered_key ||
        !key_size || key_size > BTCF_PQ_PUBLIC_KEY_DER_MAX ||
        !signature || !signature_size ||
        signature_size > BTCF_PQ_SIGNATURE_MAX ||
        !btcF_pq_ml_dsa_65_available()) return false;
    const char domain[] = "BTCN-PRESENCE-PROOF-V1";
    uint8_t message[sizeof(domain)-1+32+8+32+32];
    size_t offset = sizeof(domain)-1;
    memcpy(message, domain, offset);
    memcpy(message+offset, chain_id, 32);
    offset += 32;
    for (unsigned i = 0; i < 8; ++i)
        message[offset+i] = (uint8_t)(epoch >> (56-8*i));
    offset += 8;
    memcpy(message+offset, device_id, 32);
    memcpy(message+offset+32, reward_address, 32);
    return btcF_pq_ml_dsa_65_verify(registered_key, key_size,
        message, sizeof(message), signature, signature_size);
}
#endif
