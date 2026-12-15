#include "btcF_bft.h"
#include "btcF_crypto.h"

#include <openssl/crypto.h>
#include <string.h>

#define DOMAIN "BTCF-BFT-VOTE-V1"

static bool bytes_nonzero(const uint8_t *bytes, size_t size)
{
    size_t i;
    uint8_t aggregate = 0u;
    for (i = 0u; i < size; ++i) aggregate |= bytes[i];
    return aggregate != 0u;
}

static void put_u64(uint8_t *p, uint64_t v)
{
    size_t i;
    for (i = 0u; i < 8u; ++i) { p[i] = (uint8_t)(v & 0xffu); v >>= 8u; }
}

static bool vote_message(const btcF_bft_vote *v, uint8_t out[129])
{
    size_t o = 0u;
    static const uint8_t domain[] = DOMAIN;
    if (v == NULL || out == NULL ||
        (v->step != BTCF_BFT_PREVOTE && v->step != BTCF_BFT_PRECOMMIT) ||
        v->height == 0u ||
        !bytes_nonzero(v->chain_id, sizeof(v->chain_id)) ||
        !bytes_nonzero(v->block_id, sizeof(v->block_id)) ||
        !bytes_nonzero(v->validator_id, sizeof(v->validator_id)) ||
        !bytes_nonzero(v->public_key, sizeof(v->public_key))) return false;
    memcpy(out + o, domain, sizeof(domain) - 1u); o += sizeof(domain) - 1u;
    memcpy(out + o, v->chain_id, 32u); o += 32u;
    put_u64(out + o, v->height); o += 8u;
    put_u64(out + o, v->round); o += 8u;
    out[o++] = v->step;
    memcpy(out + o, v->block_id, 32u); o += 32u;
    memcpy(out + o, v->validator_id, 32u); o += 32u;
    return o == 129u;
}

bool btcF_bft_vote_sign(btcF_bft_vote *vote, const uint8_t private_seed[32])
{
    uint8_t message[129], derived[32];
    bool ok;
    if (vote == NULL) return false;
    OPENSSL_cleanse(vote->signature, sizeof(vote->signature));
    if (private_seed == NULL ||
        !vote_message(vote, message) ||
        !btcF_ed25519_public_key(private_seed, derived) ||
        CRYPTO_memcmp(derived, vote->public_key, 32u) != 0) return false;
    ok = btcF_ed25519_sign(private_seed, message, sizeof(message),
                           vote->signature);
    OPENSSL_cleanse(derived, sizeof(derived));
    OPENSSL_cleanse(message, sizeof(message));
    return ok;
}

bool btcF_bft_vote_verify(const btcF_bft_vote *vote)
{
    uint8_t message[129] = {0};
    bool ok;
    if (vote == NULL || !vote_message(vote, message)) {
        OPENSSL_cleanse(message, sizeof(message));
        return false;
    }
    ok = btcF_ed25519_verify(vote->public_key, message, sizeof(message),
                             vote->signature);
    OPENSSL_cleanse(message, sizeof(message));
    return ok;
}

bool btcF_bft_certificate_verify(
    const btcF_bft_vote *votes, size_t vote_count,
    const btcF_bft_validator *validators, size_t validator_count,
    size_t required_votes)
{
    size_t i, j, matched = 0u;
    const btcF_bft_vote *first;
    if (votes == NULL || validators == NULL || vote_count == 0u ||
        validator_count == 0u || validator_count > BTCF_BFT_MAX_VALIDATORS ||
        vote_count > validator_count || required_votes == 0u ||
        required_votes > validator_count) return false;
    for (i = 0u; i < validator_count; ++i) {
        for (j = 0u; j < i; ++j) {
            if (CRYPTO_memcmp(validators[i].validator_id, validators[j].validator_id, 32u) == 0 ||
                CRYPTO_memcmp(validators[i].public_key, validators[j].public_key, 32u) == 0)
                return false;
        }
    }
    first = &votes[0];
    for (i = 0u; i < vote_count; ++i) {
        bool member = false;
        if (!btcF_bft_vote_verify(&votes[i]) ||
            votes[i].height != first->height ||
            votes[i].round != first->round ||
            votes[i].step != first->step ||
            CRYPTO_memcmp(votes[i].chain_id, first->chain_id, 32u) != 0 ||
            CRYPTO_memcmp(votes[i].block_id, first->block_id, 32u) != 0)
            return false;
        for (j = 0u; j < validator_count; ++j) {
            if (CRYPTO_memcmp(votes[i].validator_id, validators[j].validator_id, 32u) == 0 &&
                CRYPTO_memcmp(votes[i].public_key, validators[j].public_key, 32u) == 0) {
                member = true; break;
            }
        }
        if (!member) return false;
        for (j = 0u; j < i; ++j)
            if (CRYPTO_memcmp(votes[i].validator_id, votes[j].validator_id, 32u) == 0)
                return false;
        ++matched;
    }
    return matched >= required_votes;
}

bool btcF_bft_vote_encode(
    const btcF_bft_vote *vote, uint8_t *output, size_t output_size)
{
    size_t offset = 0u;
    if (vote == NULL || output == NULL ||
        output_size < BTCF_BFT_VOTE_V1_SIZE ||
        !btcF_bft_vote_verify(vote)) return false;
    memcpy(output + offset, vote->chain_id, 32u); offset += 32u;
    put_u64(output + offset, vote->height); offset += 8u;
    put_u64(output + offset, vote->round); offset += 8u;
    output[offset++] = vote->step;
    memcpy(output + offset, vote->block_id, 32u); offset += 32u;
    memcpy(output + offset, vote->validator_id, 32u); offset += 32u;
    memcpy(output + offset, vote->public_key, 32u); offset += 32u;
    memcpy(output + offset, vote->signature, 64u); offset += 64u;
    return offset == BTCF_BFT_VOTE_V1_SIZE;
}

bool btcF_bft_vote_decode(
    const uint8_t *input, size_t input_size, btcF_bft_vote *vote)
{
    btcF_bft_vote decoded;
    size_t offset = 0u;
    if (vote == NULL) return false;
    memset(vote, 0, sizeof(*vote));
    memset(&decoded, 0, sizeof(decoded));
    if (input == NULL || input_size != BTCF_BFT_VOTE_V1_SIZE) return false;
    memcpy(decoded.chain_id, input + offset, 32u); offset += 32u;
    decoded.height = 0u;
    {
        size_t i;
        for (i = 0u; i < 8u; ++i)
            decoded.height |= (uint64_t)input[offset + i] << (8u * i);
    }
    offset += 8u;
    decoded.round = 0u;
    {
        size_t i;
        for (i = 0u; i < 8u; ++i)
            decoded.round |= (uint64_t)input[offset + i] << (8u * i);
    }
    offset += 8u;
    decoded.step = input[offset++];
    memcpy(decoded.block_id, input + offset, 32u); offset += 32u;
    memcpy(decoded.validator_id, input + offset, 32u); offset += 32u;
    memcpy(decoded.public_key, input + offset, 32u); offset += 32u;
    memcpy(decoded.signature, input + offset, 64u); offset += 64u;
    if (offset != BTCF_BFT_VOTE_V1_SIZE || !btcF_bft_vote_verify(&decoded)) {
        OPENSSL_cleanse(&decoded, sizeof(decoded));
        return false;
    }
    *vote = decoded;
    OPENSSL_cleanse(&decoded, sizeof(decoded));
    return true;
}
