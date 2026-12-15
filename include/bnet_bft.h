#ifndef BNET_BFT_H
#define BNET_BFT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define BNET_BFT_HASH_SIZE 32u
#define BNET_BFT_PUBLIC_KEY_SIZE 32u
#define BNET_BFT_SIGNATURE_SIZE 64u
#define BNET_BFT_VOTE_V1_SIZE 209u
#define BNET_BFT_MAX_VALIDATORS 4096u

typedef enum {
    BNET_BFT_PREVOTE = 1,
    BNET_BFT_PRECOMMIT = 2
} bnet_bft_step;

typedef struct {
    uint8_t chain_id[32];
    uint64_t height;
    uint64_t round;
    uint8_t step;
    uint8_t block_id[32];
    uint8_t validator_id[32];
    uint8_t public_key[32];
    uint8_t signature[64];
} bnet_bft_vote;

typedef struct {
    uint8_t validator_id[32];
    uint8_t public_key[32];
} bnet_bft_validator;

bool bnet_bft_vote_sign(
    bnet_bft_vote *vote,
    const uint8_t private_seed[32]);

bool bnet_bft_vote_verify(const bnet_bft_vote *vote);

/* Canonical fixed-width 209-byte vote wire encoding. Decode verifies the
 * signature and clears the output structure on failure.
 */
bool bnet_bft_vote_encode(
    const bnet_bft_vote *vote,
    uint8_t *output,
    size_t output_size);

bool bnet_bft_vote_decode(
    const uint8_t *input,
    size_t input_size,
    bnet_bft_vote *vote);

/* Verifies a same-target certificate against an explicitly supplied validator
 * set and quorum. Quorum policy and validator-set governance remain protocol
 * parameters and are not selected by this primitive.
 */
bool bnet_bft_certificate_verify(
    const bnet_bft_vote *votes,
    size_t vote_count,
    const bnet_bft_validator *validators,
    size_t validator_count,
    size_t required_votes);

#ifdef __cplusplus
}
#endif

#endif
