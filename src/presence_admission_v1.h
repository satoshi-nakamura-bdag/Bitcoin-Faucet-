#ifndef BTCN_PRESENCE_ADMISSION_V1_H
#define BTCN_PRESENCE_ADMISSION_V1_H
#include "presence_proof_v1.h"
#include "presence_epoch_v1.h"

typedef struct {
    uint8_t device_id[32];
    uint8_t reward_address[32];
    const uint8_t *public_key;
    size_t public_key_size;
    bool active;
} btcn_registered_device;

typedef struct {
    const uint8_t *signature;
    size_t signature_size;
} btcn_signed_presence;

/* Registry must be derived from authenticated prior ledger state.
 * Admission of physical devices is a separate consensus operation. */
static inline bool btcn_admitted_epoch_validate(
    const uint8_t chain[32], uint64_t epoch, uint64_t issued,
    const btcn_epoch_entry *entries, const btcn_signed_presence *proofs,
    size_t count, const btcn_registered_device *registry, size_t registry_count,
    uint64_t *next_issued)
{
    uint64_t next;
    if (!chain || !next_issued || (count && !proofs) ||
        (registry_count && !registry) ||
        !btcn_epoch_validate(issued, entries, count, &next)) return false;
    for (size_t i=1; i<registry_count; ++i)
        if (memcmp(registry[i-1].device_id,registry[i].device_id,32)>=0)
            return false;
    size_t j=0;
    for (size_t i=0; i<count; ++i) {
        while (j<registry_count &&
            memcmp(registry[j].device_id,entries[i].device_id,32)<0) ++j;
        if (j==registry_count || !registry[j].active ||
            memcmp(registry[j].device_id,entries[i].device_id,32) ||
            memcmp(registry[j].reward_address,entries[i].reward_address,32) ||
            !btcn_presence_proof_verify(chain,epoch,entries[i].device_id,
                entries[i].reward_address,registry[j].public_key,
                registry[j].public_key_size,proofs[i].signature,
                proofs[i].signature_size)) return false;
    }
    *next_issued=next;
    return true;
}
#endif
