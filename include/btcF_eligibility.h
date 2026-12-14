#ifndef BTCF_ELIGIBILITY_H
#define BTCF_ELIGIBILITY_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define BTCF_ELIGIBILITY_ID_SIZE 32u
#define BTCF_ELIGIBILITY_MAX_PROOF_SIZE (64u * 1024u)

typedef struct btcF_eligibility_registry btcF_eligibility_registry;

typedef struct {
    uint8_t chain_id[BTCF_ELIGIBILITY_ID_SIZE];
    uint8_t participant_id[BTCF_ELIGIBILITY_ID_SIZE];
    uint64_t epoch;
    uint8_t nonce[BTCF_ELIGIBILITY_ID_SIZE];
    const uint8_t *proof;
    size_t proof_size;
} btcF_eligibility_claim;

/* The verifier must validate the proof against the protocol's eligibility
 * rules. No credential scheme or identity provider is selected by this API.
 */
typedef bool (*btcF_eligibility_proof_verifier)(
    const btcF_eligibility_claim *claim,
    void *context);

btcF_eligibility_registry *btcF_eligibility_registry_create(void);
void btcF_eligibility_registry_destroy(btcF_eligibility_registry *registry);

/* Verifies a claim and records at most one accepted claim per
 * (chain_id, epoch, participant_id). The registry is in-memory, single-threaded,
 * and must be rebuilt from validated consensus history after restart.
 */
bool btcF_eligibility_verify_and_record(
    btcF_eligibility_registry *registry,
    const btcF_eligibility_claim *claim,
    btcF_eligibility_proof_verifier verifier,
    void *verifier_context);

size_t btcF_eligibility_registry_count(
    const btcF_eligibility_registry *registry);

#ifdef __cplusplus
}
#endif

#endif
