#include "btcn_bft_state_v1.h"
#include "btcF_crypto.h"
#include <assert.h>
#include <string.h>

int main(void)
{
    uint8_t chain[32], seeds[4][32], block[32], lock[32];
    btcF_bft_validator vals[4];
    btcF_bft_vote v;
    btcn_bft_state_v1 *s;
    size_t i;
    uint64_t lock_round;

    memset(chain, 0x41, 32u);
    memset(block, 0x52, 32u);
    memset(seeds, 0, sizeof(seeds));
    memset(vals, 0, sizeof(vals));
    for (i = 0u; i < 4u; ++i) {
        memset(seeds[i], (int)(i + 1u), 32u);
        memset(vals[i].validator_id, (int)(i + 11u), 32u);
        assert(btcF_ed25519_public_key(seeds[i], vals[i].public_key));
    }
    s = btcn_bft_state_v1_create(chain, vals, 4u, 1u);
    assert(s != NULL);

    memset(&v, 0, sizeof(v));
    memcpy(v.chain_id, chain, 32u);
    v.height = 1u;
    v.round = 0u;
    v.step = BTCF_BFT_PREVOTE;

    /* A validator's signed NIL vote consumes its one vote for this round. */
    memcpy(v.validator_id, vals[0].validator_id, 32u);
    memcpy(v.public_key, vals[0].public_key, 32u);
    assert(btcF_bft_vote_sign(&v, seeds[0]));
    assert(btcn_bft_state_v1_add_vote(s, &v));
    memcpy(v.block_id, block, 32u);
    assert(btcF_bft_vote_sign(&v, seeds[0]));
    assert(!btcn_bft_state_v1_add_vote(s, &v));

    for (i = 1u; i < 4u; ++i) {
        memcpy(v.validator_id, vals[i].validator_id, 32u);
        memcpy(v.public_key, vals[i].public_key, 32u);
        assert(btcF_bft_vote_sign(&v, seeds[i]));
        assert(btcn_bft_state_v1_add_vote(s, &v));
    }
    assert(btcn_bft_state_v1_get_lock(s, lock, &lock_round));
    assert(lock_round == 0u && memcmp(lock, block, 32u) == 0);

    v.step = BTCF_BFT_PRECOMMIT;
    for (i = 1u; i < 4u; ++i) {
        memcpy(v.validator_id, vals[i].validator_id, 32u);
        memcpy(v.public_key, vals[i].public_key, 32u);
        assert(btcF_bft_vote_sign(&v, seeds[i]));
        assert(btcn_bft_state_v1_add_vote(s, &v));
    }
    assert(btcn_bft_state_v1_is_committed(s, lock));
    assert(!btcn_bft_state_v1_start_round(s, 1u, 1u));
    btcn_bft_state_v1_destroy(s);
    return 0;
}
