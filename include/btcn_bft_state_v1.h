#ifndef BTCN_BFT_STATE_V1_H
#define BTCN_BFT_STATE_V1_H

#include "btcF_bft.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct btcn_bft_state_v1 btcn_bft_state_v1;

/* Equal-weight validator set only. Governance and weighted stake are not
 * implemented by this state machine.
 */
btcn_bft_state_v1 *btcn_bft_state_v1_create(
    const uint8_t chain_id[32], const btcF_bft_validator *validators,
    size_t validator_count, uint64_t initial_height);
void btcn_bft_state_v1_destroy(btcn_bft_state_v1 *state);

/* Rounds are monotonic. A lock survives round changes; this conservative
 * implementation does not support unlock proofs.
 */
bool btcn_bft_state_v1_start_round(btcn_bft_state_v1 *state,
                                   uint64_t height, uint64_t round);
bool btcn_bft_state_v1_add_vote(btcn_bft_state_v1 *state,
                                const btcF_bft_vote *vote);
bool btcn_bft_state_v1_get_lock(const btcn_bft_state_v1 *state,
                                uint8_t block_id[32], uint64_t *round);
bool btcn_bft_state_v1_has_quorum(const btcn_bft_state_v1 *state,
                                  uint8_t step, const uint8_t block_id[32]);
bool btcn_bft_state_v1_is_committed(const btcn_bft_state_v1 *state,
                                    uint8_t block_id[32]);

#endif
