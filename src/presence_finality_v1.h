#ifndef BTCN_PRESENCE_FINALITY_V1_H
#define BTCN_PRESENCE_FINALITY_V1_H
#include "presence_admission_v1.h"
#include "../include/btcF_bft_hybrid.h"
#include <openssl/evp.h>

/* Canonical commitment: domain, chain, previous commitment, epoch,
 * entry count, then sorted device IDs and rewards. */
static inline bool btcn_hash_u64(EVP_MD_CTX *ctx, uint64_t n)
{
    uint8_t bytes[8];
    for (unsigned i = 0; i < 8; ++i)
        bytes[i] = (uint8_t)(n >> (56 - 8*i));
    return EVP_DigestUpdate(ctx, bytes, sizeof(bytes)) == 1;
}
static inline bool btcn_presence_commitment(const uint8_t chain[32],
    const uint8_t previous[32], uint64_t epoch,
    const btcn_epoch_entry *entries, size_t count, uint8_t out[32])
{
    if (!chain || !previous || !out || (count && !entries)) return false;
    EVP_MD_CTX *ctx = EVP_MD_CTX_new();
    if (!ctx) return false;
    const char domain[] = "BTCN-PRESENCE-V1-ADDRESS";
    unsigned length = 0;
    bool ok = EVP_DigestInit_ex(ctx, EVP_sha256(), NULL) == 1 &&
        EVP_DigestUpdate(ctx, domain, sizeof(domain)-1) == 1 &&
        EVP_DigestUpdate(ctx, chain, 32) == 1 &&
        EVP_DigestUpdate(ctx, previous, 32) == 1 &&
        btcn_hash_u64(ctx, epoch) && btcn_hash_u64(ctx, count);
    for (size_t i = 0; ok && i < count; ++i)
        ok = EVP_DigestUpdate(ctx, entries[i].device_id, 32) == 1 &&
            btcn_hash_u64(ctx, entries[i].reward) &&
            EVP_DigestUpdate(ctx, entries[i].reward_address, 32) == 1;
    ok = ok && EVP_DigestFinal_ex(ctx, out, &length) == 1 && length == 32;
    EVP_MD_CTX_free(ctx);
    return ok;
}
/* Validator set and eligibility must come from authenticated prior state.
 * This is certificate application, not a complete consensus engine. */
static inline bool btcn_presence_finalize(btcn_epoch_state *state,
    const uint8_t chain[32], uint8_t tip[32], uint64_t epoch,
    const btcn_epoch_entry *entries, size_t count,
    const btcn_signed_presence *proofs,
    const btcn_registered_device *registry, size_t registry_count,
    const btcF_bft_hybrid_vote *votes, size_t vote_count,
    const btcF_bft_hybrid_validator *validators, size_t validator_count)
{
    if (!state || !chain || !tip || !votes || !validators ||
        !validator_count || validator_count > BTCF_BFT_HYBRID_MAX_VALIDATORS ||
        vote_count > validator_count || vote_count <= 2*validator_count/3)
        return false;
    btcn_epoch_state next = *state;
    uint8_t commitment[32];
    uint64_t admitted_issued;
    if (!btcn_admitted_epoch_validate(chain, epoch, state->issued, entries,
        proofs, count, registry, registry_count, &admitted_issued) ||
        !btcn_epoch_apply(&next, epoch, entries, count) ||
        next.issued != admitted_issued ||
        !btcn_presence_commitment(chain, tip, epoch, entries, count, commitment))
        return false;
    for (size_t i = 0; i < vote_count; ++i)
        if (votes[i].height != epoch ||
            votes[i].step != BTCF_BFT_HYBRID_PRECOMMIT ||
            memcmp(votes[i].chain_id, chain, 32) ||
            memcmp(votes[i].block_id, commitment, 32))
            return false;
    if (!btcF_bft_hybrid_certificate_verify(votes, vote_count, validators,
        validator_count, 2*validator_count/3+1)) return false;
    *state = next;
    memcpy(tip, commitment, 32);
    return true;
}
#endif
