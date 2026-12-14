#include "btcF_proposer.h"

#include <openssl/crypto.h>
#include <openssl/evp.h>

#include <string.h>

static void write_u64_le(uint8_t out[8], uint64_t value)
{
    size_t i;
    for (i = 0u; i < 8u; ++i) {
        out[i] = (uint8_t)(value & UINT64_C(0xff));
        value >>= 8u;
    }
}

static bool candidates_are_canonical(const uint8_t *ids, size_t count)
{
    size_t i;
    if (ids == NULL || count == 0u ||
        count > SIZE_MAX / BTCF_PROPOSER_ID_SIZE) return false;
    for (i = 1u; i < count; ++i) {
        int cmp = memcmp(ids + (i - 1u) * BTCF_PROPOSER_ID_SIZE,
                         ids + i * BTCF_PROPOSER_ID_SIZE,
                         BTCF_PROPOSER_ID_SIZE);
        if (cmp >= 0) return false;
    }
    return true;
}

static bool derive_index(
    const uint8_t chain_id[BTCF_PROPOSER_ID_SIZE],
    uint64_t epoch, uint64_t slot,
    const uint8_t *ids, size_t count,
    const uint8_t seed[BTCF_PROPOSER_SEED_SIZE],
    uint64_t *index, uint64_t *counter, uint8_t context_hash[32])
{
    static const uint8_t domain[] = "BTCF-PROPOSER-SELECT-V1";
    uint8_t input[sizeof(domain) - 1u + 32u + 8u + 8u + 32u + 32u + 8u];
    uint8_t candidate_set_hash[32];
    uint8_t digest[EVP_MAX_MD_SIZE];
    uint8_t epoch_le[8], slot_le[8], counter_le[8];
    unsigned int digest_len = 0u;
    uint64_t n = (uint64_t)count;
    uint64_t threshold = (uint64_t)(0u - n) % n;
    uint64_t attempt;
    size_t offset;
    EVP_MD_CTX *ctx;
    bool ok = false;

    if (chain_id == NULL || seed == NULL || index == NULL ||
        counter == NULL || context_hash == NULL || n == 0u) return false;

    {
        EVP_MD_CTX *set_ctx = EVP_MD_CTX_new();
        static const uint8_t set_domain[] = "BTCF-PROPOSER-SET-V1";
        unsigned int set_hash_len = 0u;
        uint8_t count_le[8];
        if (set_ctx == NULL) return false;
        write_u64_le(count_le, (uint64_t)count);
        if (EVP_DigestInit_ex(set_ctx, EVP_sha256(), NULL) != 1 ||
            EVP_DigestUpdate(set_ctx, set_domain, sizeof(set_domain) - 1u) != 1 ||
            EVP_DigestUpdate(set_ctx, count_le, sizeof(count_le)) != 1 ||
            EVP_DigestUpdate(set_ctx, ids, count * BTCF_PROPOSER_ID_SIZE) != 1 ||
            EVP_DigestFinal_ex(set_ctx, candidate_set_hash, &set_hash_len) != 1 ||
            set_hash_len != 32u) {
            EVP_MD_CTX_free(set_ctx);
            return false;
        }
        EVP_MD_CTX_free(set_ctx);
    }
    write_u64_le(epoch_le, epoch);
    write_u64_le(slot_le, slot);
    offset = 0u;
    memcpy(input + offset, domain, sizeof(domain) - 1u);
    offset += sizeof(domain) - 1u;
    memcpy(input + offset, chain_id, 32u); offset += 32u;
    memcpy(input + offset, epoch_le, 8u); offset += 8u;
    memcpy(input + offset, slot_le, 8u); offset += 8u;
    memcpy(input + offset, candidate_set_hash, 32u); offset += 32u;
    memcpy(input + offset, seed, 32u); offset += 32u;

    if (EVP_Digest(input, offset, context_hash, &digest_len, EVP_sha256(), NULL) != 1 || digest_len != 32u) return false;

    ctx = EVP_MD_CTX_new();
    if (ctx == NULL) return false;
    for (attempt = 0u; attempt < UINT64_C(1024); ++attempt) {
        uint64_t value;
        write_u64_le(counter_le, attempt);
        memcpy(input + offset, counter_le, 8u);
        if (EVP_DigestInit_ex(ctx, EVP_sha256(), NULL) != 1 ||
            EVP_DigestUpdate(ctx, input, sizeof(input)) != 1 ||
            EVP_DigestFinal_ex(ctx, digest, &digest_len) != 1 ||
            digest_len != 32u) break;
        value = 0u;
        for (size_t j = 0u; j < 8u; ++j)
            value = (value << 8u) | digest[j];
        if (value >= threshold) {
            *index = value % n;
            *counter = attempt;
            ok = true;
            break;
        }
    }
    EVP_MD_CTX_free(ctx);
    OPENSSL_cleanse(digest, sizeof(digest));
    OPENSSL_cleanse(candidate_set_hash, sizeof(candidate_set_hash));
    OPENSSL_cleanse(input, sizeof(input));
    return ok;
}

bool btcF_proposer_select(
    const uint8_t chain_id[BTCF_PROPOSER_ID_SIZE],
    uint64_t epoch, uint64_t slot,
    const uint8_t *candidate_ids, size_t candidate_count,
    const uint8_t randomness_seed[BTCF_PROPOSER_SEED_SIZE],
    btcF_proposer_proof *proof)
{
    uint64_t index, counter;
    uint8_t context_hash[32];
    if (proof == NULL || chain_id == NULL || randomness_seed == NULL ||
        !candidates_are_canonical(candidate_ids, candidate_count) ||
        !derive_index(chain_id, epoch, slot, candidate_ids, candidate_count,
                      randomness_seed, &index, &counter, context_hash)) return false;
    memcpy(proof->randomness_seed, randomness_seed, BTCF_PROPOSER_SEED_SIZE);
    memcpy(proof->context_hash, context_hash, sizeof(context_hash));
    proof->retry_counter = counter;
    proof->selected_index = index;
    return true;
}

bool btcF_proposer_verify(
    const uint8_t chain_id[BTCF_PROPOSER_ID_SIZE],
    uint64_t epoch, uint64_t slot,
    const uint8_t *candidate_ids, size_t candidate_count,
    const btcF_proposer_proof *proof)
{
    uint64_t index, counter;
    uint8_t context_hash[32];
    if (proof == NULL ||
        !candidates_are_canonical(candidate_ids, candidate_count) ||
        !derive_index(chain_id, epoch, slot, candidate_ids, candidate_count,
                      proof->randomness_seed, &index, &counter, context_hash)) return false;
    return index == proof->selected_index && counter == proof->retry_counter &&
           CRYPTO_memcmp(context_hash, proof->context_hash, sizeof(context_hash)) == 0;
}
