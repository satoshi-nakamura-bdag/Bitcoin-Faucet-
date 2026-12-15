#ifndef BTCN_BFT_COMMIT_H
#define BTCN_BFT_COMMIT_H

#include "btcF_bft.h"
#include "btcF_block.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct btcn_bft_commit_gate btcn_bft_commit_gate;

/* Creates an in-memory finality gate anchored to an explicitly supplied
 * genesis header and validator set. Validator-set governance is external.
 */
btcn_bft_commit_gate *btcn_bft_commit_gate_create(
    const uint8_t chain_id[32],
    const btcF_block_header *genesis_header,
    const btcF_bft_validator *validators,
    size_t validator_count);

void btcn_bft_commit_gate_destroy(btcn_bft_commit_gate *gate);

/* Advances the in-memory tip only when a candidate directly extends the
 * current tip and carries a valid >2/3 PRECOMMIT certificate from the
 * configured validator set. This does not collect votes or persist state.
 */
bool btcn_bft_commit_gate_verify_and_commit(
    btcn_bft_commit_gate *gate,
    const btcF_block_header *candidate,
    const btcF_bft_vote *votes,
    size_t vote_count);

/* Saves the committed tip atomically with chain/genesis/validator-set binding. */
bool btcn_bft_commit_gate_save_snapshot(
    const btcn_bft_commit_gate *gate,
    const char *path);

/* Loads a previously saved tip only when chain, genesis and validator set match. */
bool btcn_bft_commit_gate_load_snapshot(
    btcn_bft_commit_gate *gate,
    const char *path);

bool btcn_bft_commit_gate_get_tip(
    const btcn_bft_commit_gate *gate,
    btcF_block_header *tip,
    uint8_t tip_hash[32]);

#ifdef __cplusplus
}
#endif

#endif
