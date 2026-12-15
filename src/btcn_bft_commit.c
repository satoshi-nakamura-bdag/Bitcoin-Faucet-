#include "btcn_bft_commit.h"

#include <openssl/crypto.h>
#include <stdlib.h>
#include <string.h>

struct btcn_bft_commit_gate {
    uint8_t chain_id[32];
    btcF_block_header tip;
    uint8_t tip_hash[32];
    btcF_bft_validator *validators;
    size_t validator_count;
};

static bool nonzero(const uint8_t *data, size_t size)
{
    size_t i;
    uint8_t value = 0u;
    for (i = 0u; i < size; ++i) value |= data[i];
    return value != 0u;
}

btcn_bft_commit_gate *btcn_bft_commit_gate_create(
    const uint8_t chain_id[32],
    const btcF_block_header *genesis_header,
    const btcF_bft_validator *validators,
    size_t validator_count)
{
    btcn_bft_commit_gate *gate;
    if (chain_id == NULL || genesis_header == NULL || validators == NULL ||
        !nonzero(chain_id, 32u) || validator_count == 0u ||
        validator_count > BTCF_BFT_MAX_VALIDATORS ||
        genesis_header->height != 0u ||
        !btcF_block_header_is_valid(genesis_header))
        return NULL;
    gate = (btcn_bft_commit_gate *)calloc(1u, sizeof(*gate));
    if (gate == NULL) return NULL;
    gate->validators = (btcF_bft_validator *)malloc(
        validator_count * sizeof(*gate->validators));
    if (gate->validators == NULL) {
        free(gate);
        return NULL;
    }
    memcpy(gate->chain_id, chain_id, 32u);
    memcpy(&gate->tip, genesis_header, sizeof(gate->tip));
    memcpy(gate->validators, validators,
           validator_count * sizeof(*gate->validators));
    gate->validator_count = validator_count;
    if (!btcF_block_header_hash(&gate->tip, gate->tip_hash)) {
        free(gate->validators);
        free(gate);
        return NULL;
    }
    return gate;
}

void btcn_bft_commit_gate_destroy(btcn_bft_commit_gate *gate)
{
    if (gate == NULL) return;
    if (gate->validators != NULL) {
        OPENSSL_cleanse(gate->validators,
                        gate->validator_count * sizeof(*gate->validators));
        free(gate->validators);
    }
    OPENSSL_cleanse(gate, sizeof(*gate));
    free(gate);
}

bool btcn_bft_commit_gate_verify_and_commit(
    btcn_bft_commit_gate *gate,
    const btcF_block_header *candidate,
    const btcF_bft_vote *votes,
    size_t vote_count)
{
    uint8_t candidate_hash[32];
    size_t i, required_votes;
    bool ok = false;

    if (gate == NULL || candidate == NULL || votes == NULL ||
        vote_count == 0u || !btcF_block_header_is_valid(candidate) ||
        !btcF_block_header_extends(&gate->tip, candidate) ||
        !btcF_block_header_hash(candidate, candidate_hash))
        return false;

    for (i = 0u; i < vote_count; ++i) {
        if (votes[i].step != BTCF_BFT_PRECOMMIT ||
            votes[i].height != candidate->height ||
            CRYPTO_memcmp(votes[i].chain_id, gate->chain_id, 32u) != 0 ||
            CRYPTO_memcmp(votes[i].block_id, candidate_hash, 32u) != 0)
            goto done;
    }

    required_votes = (gate->validator_count * 2u) / 3u + 1u;
    if (!btcF_bft_certificate_verify(
            votes, vote_count, gate->validators, gate->validator_count,
            required_votes))
        goto done;

    memcpy(&gate->tip, candidate, sizeof(gate->tip));
    memcpy(gate->tip_hash, candidate_hash, sizeof(gate->tip_hash));
    ok = true;

done:
    OPENSSL_cleanse(candidate_hash, sizeof(candidate_hash));
    return ok;
}

bool btcn_bft_commit_gate_get_tip(
    const btcn_bft_commit_gate *gate,
    btcF_block_header *tip,
    uint8_t tip_hash[32])
{
    if (gate == NULL || tip == NULL || tip_hash == NULL) return false;
    memcpy(tip, &gate->tip, sizeof(*tip));
    memcpy(tip_hash, gate->tip_hash, 32u);
    return true;
}
