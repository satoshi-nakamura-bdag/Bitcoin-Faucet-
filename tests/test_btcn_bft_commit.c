#include "btcn_bft_commit.h"
#include "btcF_crypto.h"

#include <assert.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>

static void make_votes(
    btcF_bft_vote votes[3],
    uint8_t seeds[3][32],
    const btcF_bft_validator validators[3],
    const uint8_t chain_id[32],
    uint64_t height,
    const uint8_t block_hash[32])
{
    size_t i;
    memset(votes, 0, 3u * sizeof(*votes));
    for (i = 0u; i < 3u; ++i) {
        memcpy(votes[i].chain_id, chain_id, 32u);
        votes[i].height = height;
        votes[i].step = BTCF_BFT_PRECOMMIT;
        memcpy(votes[i].block_id, block_hash, 32u);
        memcpy(votes[i].validator_id, validators[i].validator_id, 32u);
        memcpy(votes[i].public_key, validators[i].public_key, 32u);
        assert(btcF_bft_vote_sign(&votes[i], seeds[i]));
    }
}

int main(void)
{
    uint8_t chain_id[32], seeds[3][32], block_hash[32], tip_hash[32];
    btcF_bft_validator validators[3];
    btcF_bft_vote votes[3];
    btcF_block_header genesis, block1, block2, tip;
    btcn_bft_commit_gate *gate, *recovered;
    uint8_t wrong_chain_id[32];
    int snapshot_fd;
    char snapshot_path[128];
    size_t i;

    memset(chain_id, 0x31, sizeof(chain_id));
    memset(seeds, 0, sizeof(seeds));
    memset(validators, 0, sizeof(validators));
    for (i = 0u; i < 3u; ++i) {
        memset(seeds[i], (int)(i + 7u), 32u);
        memset(validators[i].validator_id, (int)(0x51u + i), 32u);
        assert(btcF_ed25519_public_key(seeds[i], validators[i].public_key));
    }

    memset(&genesis, 0, sizeof(genesis));
    genesis.version = BTCF_BLOCK_HEADER_V1_VERSION;
    genesis.height = 0u;
    genesis.timestamp = 1u;
    gate = btcn_bft_commit_gate_create(chain_id, &genesis, validators, 3u);
    assert(gate != NULL);

    assert(btcF_block_header_hash(&genesis, block_hash));
    memset(&block1, 0, sizeof(block1));
    block1.version = BTCF_BLOCK_HEADER_V1_VERSION;
    block1.height = 1u;
    block1.timestamp = 2u;
    memcpy(block1.previous_block_hash, block_hash, 32u);
    assert(btcF_block_header_hash(&block1, block_hash));
    make_votes(votes, seeds, validators, chain_id, 1u, block_hash);
    {
        size_t nil_index;
        for (nil_index = 0u; nil_index < 3u; ++nil_index) {
            memset(votes[nil_index].block_id, 0,
                   sizeof(votes[nil_index].block_id));
            assert(btcF_bft_vote_sign(&votes[nil_index], seeds[nil_index]));
        }
        assert(!btcn_bft_commit_gate_verify_and_commit(gate, &block1, votes, 3u));
        assert(btcn_bft_commit_gate_get_tip(gate, &tip, tip_hash));
        assert(tip.height == 0u);
    }
    make_votes(votes, seeds, validators, chain_id, 1u, block_hash);
    assert(!btcn_bft_commit_gate_verify_and_commit(gate, &block1, votes, 2u));
    assert(btcn_bft_commit_gate_verify_and_commit(gate, &block1, votes, 3u));

    assert(btcn_bft_commit_gate_get_tip(gate, &tip, tip_hash));
    assert(tip.height == 1u);
    assert(memcmp(tip_hash, block_hash, 32u) == 0);

    block2 = block1;
    block2.height = 2u;
    block2.timestamp = 3u;
    memcpy(block2.previous_block_hash, block_hash, 32u);
    assert(btcF_block_header_hash(&block2, block_hash));
    make_votes(votes, seeds, validators, chain_id, 2u, block_hash);
    votes[0].step = BTCF_BFT_PREVOTE;
    assert(btcF_bft_vote_sign(&votes[0], seeds[0]));
    assert(!btcn_bft_commit_gate_verify_and_commit(gate, &block2, votes, 3u));
    assert(btcn_bft_commit_gate_get_tip(gate, &tip, tip_hash));
    assert(tip.height == 1u);

    make_votes(votes, seeds, validators, chain_id, 2u, block_hash);
    assert(btcn_bft_commit_gate_verify_and_commit(gate, &block2, votes, 3u));
    assert(btcn_bft_commit_gate_get_tip(gate, &tip, tip_hash));
    assert(tip.height == 2u);

    (void)snprintf(snapshot_path, sizeof(snapshot_path),
                   "/tmp/btcn_bft_commit_%ld.snapshot", (long)getpid());
    assert(btcn_bft_commit_gate_save_snapshot(gate, snapshot_path));
    memset(wrong_chain_id, 0x32, sizeof(wrong_chain_id));
    recovered = btcn_bft_commit_gate_create(wrong_chain_id, &genesis, validators, 3u);
    assert(recovered != NULL);
    assert(!btcn_bft_commit_gate_load_snapshot(recovered, snapshot_path));
    btcn_bft_commit_gate_destroy(recovered);

    /* A snapshot must not be accepted under a different validator set. */
    {
        btcF_bft_validator changed_validators[3];
        memcpy(changed_validators, validators, sizeof(changed_validators));
        changed_validators[1].public_key[0] ^= 0x80u;
        recovered = btcn_bft_commit_gate_create(
            chain_id, &genesis, changed_validators, 3u);
        assert(recovered != NULL);
        assert(!btcn_bft_commit_gate_load_snapshot(recovered, snapshot_path));
        btcn_bft_commit_gate_destroy(recovered);

        /* Validator order is committed too; a reordered set is not equivalent. */
        memcpy(changed_validators, validators, sizeof(changed_validators));
        {
            btcF_bft_validator temporary = changed_validators[0];
            changed_validators[0] = changed_validators[1];
            changed_validators[1] = temporary;
        }
        recovered = btcn_bft_commit_gate_create(
            chain_id, &genesis, changed_validators, 3u);
        assert(recovered != NULL);
        assert(!btcn_bft_commit_gate_load_snapshot(recovered, snapshot_path));
        btcn_bft_commit_gate_destroy(recovered);
    }

    recovered = btcn_bft_commit_gate_create(chain_id, &genesis, validators, 3u);
    assert(recovered != NULL);
    assert(btcn_bft_commit_gate_load_snapshot(recovered, snapshot_path));
    assert(btcn_bft_commit_gate_get_tip(recovered, &tip, tip_hash));
    assert(tip.height == 2u);
    assert(memcmp(tip_hash, block_hash, 32u) == 0);
    btcn_bft_commit_gate_destroy(recovered);

    snapshot_fd = open(snapshot_path, O_WRONLY);
    assert(snapshot_fd >= 0);
    assert(lseek(snapshot_fd, 120, SEEK_SET) == 120);
    {
        uint8_t damaged = 0xffu;
        assert(write(snapshot_fd, &damaged, 1u) == 1);
    }
    assert(close(snapshot_fd) == 0);
    recovered = btcn_bft_commit_gate_create(chain_id, &genesis, validators, 3u);
    assert(recovered != NULL);
    assert(!btcn_bft_commit_gate_load_snapshot(recovered, snapshot_path));
    btcn_bft_commit_gate_destroy(recovered);
    assert(unlink(snapshot_path) == 0);

    btcn_bft_commit_gate_destroy(gate);
    return 0;
}
