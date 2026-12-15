#ifndef BTCF_BFT_HYBRID_H
#define BTCF_BFT_HYBRID_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define BTCF_BFT_HYBRID_VOTE_FIXED_SIZE 226u
#define BTCF_BFT_HYBRID_MAX_PUBLIC_KEY_DER 4096u
#define BTCF_BFT_HYBRID_MAX_SIGNATURE 4096u
#define BTCF_BFT_HYBRID_MAX_VOTE_SIZE (226u + 4096u + 4096u)
#define BTCF_BFT_HYBRID_MAX_VALIDATORS 4096u
typedef enum { BTCF_BFT_HYBRID_PREVOTE = 1, BTCF_BFT_HYBRID_PRECOMMIT = 2 } btcF_bft_hybrid_step;
/* An all-zero block_id is the canonical NIL target for PREVOTE or
 * PRECOMMIT. It can be certified but does not itself finalize a block.
 */
typedef struct {
    uint8_t chain_id[32];
    uint64_t height;
    uint64_t round;
    uint8_t step;
    uint8_t block_id[32];
    uint8_t validator_id[32];
    uint8_t ed25519_public_key[32];
    const uint8_t *ml_dsa_public_key_der;
    size_t ml_dsa_public_key_der_size;
    uint8_t ed25519_signature[64];
    const uint8_t *ml_dsa_signature;
    size_t ml_dsa_signature_size;
} btcF_bft_hybrid_vote;
typedef struct {
    uint8_t validator_id[32];
    uint8_t ed25519_public_key[32];
    const uint8_t *ml_dsa_public_key_der;
    size_t ml_dsa_public_key_der_size;
} btcF_bft_hybrid_validator;
bool btcF_bft_hybrid_vote_sign(btcF_bft_hybrid_vote *vote,
    const uint8_t ed25519_private_seed[32],
    const uint8_t *ml_dsa_private_key_der, size_t ml_dsa_private_key_der_size,
    uint8_t *ml_dsa_signature_output, size_t ml_dsa_signature_capacity);
bool btcF_bft_hybrid_vote_verify(const btcF_bft_hybrid_vote *vote);
bool btcF_bft_hybrid_vote_encode(const btcF_bft_hybrid_vote *vote,
    uint8_t *output, size_t output_capacity, size_t *output_size);
/* Decoded PQ key/signature pointers borrow memory from input. */
bool btcF_bft_hybrid_vote_decode(const uint8_t *input, size_t input_size,
    btcF_bft_hybrid_vote *vote);
bool btcF_bft_hybrid_certificate_verify(
    const btcF_bft_hybrid_vote *votes, size_t vote_count,
    const btcF_bft_hybrid_validator *validators, size_t validator_count,
    size_t required_votes);
#ifdef __cplusplus
}
#endif
#endif
