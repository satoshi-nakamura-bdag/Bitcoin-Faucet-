#ifndef BTCF_BFT_H
#define BTCF_BFT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define BTCF_BFT_HASH_SIZE 32u
#define BTCF_BFT_PUBLIC_KEY_SIZE 32u
#define BTCF_BFT_SIGNATURE_SIZE 64u
#define BTCF_BFT_VOTE_V1_SIZE 209u
#define BTCF_BFT_MAX_VALIDATORS 4096u

typedef enum {
    BTCF_BFT_PREVOTE = 1,
    BTCF_BFT_PRECOMMIT = 2
} btcF_bft_step;

/* An all-zero block_id is the canonical NIL vote target. NIL votes can
 * form prevote/precommit certificates but never finalize a block.
 */
typedef struct {
    uint8_t chain_id[32];
    uint64_t height;
    uint64_t round;
    uint8_t step;
    uint8_t block_id[32];
    uint8_t validator_id[32];
    uint8_t public_key[32];
    uint8_t signature[64];
} btcF_bft_vote;

typedef struct {
    uint8_t validator_id[32];
    uint8_t public_key[32];
} btcF_bft_validator;

bool btcF_bft_vote_sign(
    btcF_bft_vote *vote,
    const uint8_t private_seed[32]);

bool btcF_bft_vote_verify(const btcF_bft_vote *vote);

/* Canonical fixed-width 209-byte vote wire encoding. Decode verifies the
 * signature and clears the output structure on failure.
 */
bool btcF_bft_vote_encode(
    const btcF_bft_vote *vote,
    uint8_t *output,
    size_t output_size);

bool btcF_bft_vote_decode(
    const uint8_t *input,
    size_t input_size,
    btcF_bft_vote *vote);

/* Verifies a same-target certificate against an explicitly supplied validator
 * set and quorum. Quorum policy and validator-set governance remain protocol
 * parameters and are not selected by this primitive.
 */
bool btcF_bft_certificate_verify(
    const btcF_bft_vote *votes,
    size_t vote_count,
    const btcF_bft_validator *validators,
    size_t validator_count,
    size_t required_votes);

#ifdef __cplusplus
}
#endif

#endif
