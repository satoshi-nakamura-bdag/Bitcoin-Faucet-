#include "btcF_bft.h"
#include "btcF_crypto.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

_Static_assert(BTCF_BFT_VOTE_V1_SIZE == 209u,
               "BFT V1 vote field encoding size must remain canonical");

int main(void)
{
    uint8_t seeds[3][32], chain[32], block[32];
    btcF_bft_vote votes[3];
    btcF_bft_validator validators[3];
    size_t i;
    uint8_t wire[BTCF_BFT_VOTE_V1_SIZE];
    btcF_bft_vote decoded;
    memset(chain, 0x41, sizeof(chain));
    memset(block, 0x52, sizeof(block));
    memset(seeds, 0, sizeof(seeds));
    memset(votes, 0, sizeof(votes));
    for (i = 0u; i < 3u; ++i) {
        memset(seeds[i], (int)(i + 1u), 32u);
        memcpy(votes[i].chain_id, chain, 32u);
        votes[i].height = 12u;
        votes[i].round = 0u;
        votes[i].step = BTCF_BFT_PRECOMMIT;
        memcpy(votes[i].block_id, block, 32u);
        memset(votes[i].validator_id, (int)(0x60u + i), 32u);
        assert(btcF_ed25519_public_key(seeds[i], votes[i].public_key));
        memcpy(validators[i].validator_id, votes[i].validator_id, 32u);
        memcpy(validators[i].public_key, votes[i].public_key, 32u);
        assert(btcF_bft_vote_sign(&votes[i], seeds[i]));
        assert(btcF_bft_vote_verify(&votes[i]));
    }
    assert(btcF_bft_certificate_verify(votes, 3u, validators, 3u, 2u));
    {
        btcF_bft_vote nil_votes[3];
        size_t step_index;
        const uint8_t nil_steps[2] = {
            BTCF_BFT_PREVOTE, BTCF_BFT_PRECOMMIT
        };
        for (step_index = 0u; step_index < 2u; ++step_index) {
            for (i = 0u; i < 3u; ++i) {
                nil_votes[i] = votes[i];
                memset(nil_votes[i].block_id, 0, sizeof(nil_votes[i].block_id));
                nil_votes[i].step = nil_steps[step_index];
                assert(btcF_bft_vote_sign(&nil_votes[i], seeds[i]));
                assert(btcF_bft_vote_verify(&nil_votes[i]));
            }
            assert(btcF_bft_certificate_verify(
                nil_votes, 3u, validators, 3u, 2u));
        }
        assert(btcF_bft_vote_encode(&nil_votes[0], wire, sizeof(wire)));
        assert(btcF_bft_vote_decode(wire, sizeof(wire), &decoded));
        assert(memcmp(decoded.block_id, nil_votes[0].block_id, 32u) == 0);
        nil_votes[2] = votes[2];
        assert(!btcF_bft_certificate_verify(
            nil_votes, 3u, validators, 3u, 2u));
    }
    assert(btcF_bft_vote_encode(&votes[0], wire, sizeof(wire)));
    memset(&decoded, 0xA5, sizeof(decoded));
    assert(btcF_bft_vote_decode(wire, sizeof(wire), &decoded));
    assert(decoded.height == votes[0].height);
    assert(decoded.round == votes[0].round && decoded.step == votes[0].step);
    assert(memcmp(&decoded.chain_id, &votes[0].chain_id, 32u) == 0);
    assert(memcmp(&decoded.signature, &votes[0].signature, 64u) == 0);
    wire[BTCF_BFT_VOTE_V1_SIZE - 1u] ^= 1u;
    assert(!btcF_bft_vote_decode(wire, sizeof(wire), &decoded));
    {
        btcF_bft_vote zero;
        memset(&zero, 0xA5, sizeof(zero));
        assert(!btcF_bft_vote_decode(wire, sizeof(wire) - 1u, &zero));
        {
            const uint8_t *bytes = (const uint8_t *)&zero;
            size_t k;
            for (k = 0u; k < sizeof(zero); ++k) assert(bytes[k] == 0u);
        }
    }
    assert(!btcF_bft_vote_encode(&votes[0], wire, sizeof(wire) - 1u));
    {
        btcF_bft_vote invalid = votes[0];
        memset(invalid.chain_id, 0, sizeof(invalid.chain_id));
        assert(!btcF_bft_vote_verify(&invalid));
        invalid = votes[0];
        memset(invalid.validator_id, 0, sizeof(invalid.validator_id));
        assert(!btcF_bft_vote_verify(&invalid));
        invalid = votes[0];
        memset(invalid.signature, 0, sizeof(invalid.signature));
        memset(invalid.block_id, 0, sizeof(invalid.block_id));
        assert(!btcF_bft_vote_verify(&invalid));
        invalid = votes[0];
        memset(invalid.signature, 0xA5, sizeof(invalid.signature));
        memset(invalid.chain_id, 0, sizeof(invalid.chain_id));
        assert(!btcF_bft_vote_sign(&invalid, seeds[0]));
        {
            uint8_t zero_signature[BTCF_BFT_SIGNATURE_SIZE] = {0};
            assert(memcmp(invalid.signature, zero_signature,
                          sizeof(zero_signature)) == 0);
        }
    }
    assert(!btcF_bft_certificate_verify(votes, 1u, validators, 3u, 2u));
    votes[2].block_id[0] ^= 1u;
    assert(!btcF_bft_certificate_verify(votes, 3u, validators, 3u, 2u));
    puts("BTCF BFT vote and certificate tests passed.");
    return 0;
}
