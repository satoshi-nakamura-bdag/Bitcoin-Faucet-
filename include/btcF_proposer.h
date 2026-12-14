#ifndef BTCF_PROPOSER_H
#define BTCF_PROPOSER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define BTCF_PROPOSER_ID_SIZE 32u
#define BTCF_PROPOSER_SEED_SIZE 32u

typedef struct {
    uint8_t randomness_seed[BTCF_PROPOSER_SEED_SIZE];
    uint8_t context_hash[32];
    uint64_t retry_counter;
    uint64_t selected_index;
} btcF_proposer_proof;

/* Candidate IDs must be strictly lexicographically sorted and unique.
 * The seed must come from a separately specified public randomness protocol.
 * This module does not generate or authenticate that seed.
 */
bool btcF_proposer_select(
    const uint8_t chain_id[BTCF_PROPOSER_ID_SIZE],
    uint64_t epoch,
    uint64_t slot,
    const uint8_t *candidate_ids,
    size_t candidate_count,
    const uint8_t randomness_seed[BTCF_PROPOSER_SEED_SIZE],
    btcF_proposer_proof *proof);

bool btcF_proposer_verify(
    const uint8_t chain_id[BTCF_PROPOSER_ID_SIZE],
    uint64_t epoch,
    uint64_t slot,
    const uint8_t *candidate_ids,
    size_t candidate_count,
    const btcF_proposer_proof *proof);

#ifdef __cplusplus
}
#endif

#endif
