#include "btcF_eligibility.h"

#include <openssl/crypto.h>

#include <stdlib.h>
#include <string.h>

#define BTCF_ELIGIBILITY_INITIAL_CAPACITY 16u
#define BTCF_ELIGIBILITY_MAX_RECORDS 1000000u

typedef struct {
    uint8_t chain_id[BTCF_ELIGIBILITY_ID_SIZE];
    uint8_t participant_id[BTCF_ELIGIBILITY_ID_SIZE];
    uint64_t epoch;
} eligibility_record;

struct btcF_eligibility_registry {
    eligibility_record *records;
    size_t count;
    size_t capacity;
};

static bool bytes_are_nonzero(const uint8_t *bytes, size_t size)
{
    uint8_t aggregate = 0u;
    size_t i;
    for (i = 0u; i < size; ++i) aggregate |= bytes[i];
    return aggregate != 0u;
}

static bool claim_is_valid(const btcF_eligibility_claim *claim)
{
    return claim != NULL &&
           bytes_are_nonzero(claim->chain_id, sizeof(claim->chain_id)) &&
           bytes_are_nonzero(claim->participant_id,
                             sizeof(claim->participant_id)) &&
           bytes_are_nonzero(claim->nonce, sizeof(claim->nonce)) &&
           claim->proof != NULL && claim->proof_size != 0u &&
           claim->proof_size <= BTCF_ELIGIBILITY_MAX_PROOF_SIZE;
}

static bool record_matches(const eligibility_record *record,
                           const btcF_eligibility_claim *claim)
{
    return record->epoch == claim->epoch &&
           CRYPTO_memcmp(record->chain_id, claim->chain_id,
                         BTCF_ELIGIBILITY_ID_SIZE) == 0 &&
           CRYPTO_memcmp(record->participant_id, claim->participant_id,
                         BTCF_ELIGIBILITY_ID_SIZE) == 0;
}

btcF_eligibility_registry *btcF_eligibility_registry_create(void)
{
    return (btcF_eligibility_registry *)calloc(
        1u, sizeof(btcF_eligibility_registry));
}

void btcF_eligibility_registry_destroy(btcF_eligibility_registry *registry)
{
    if (registry == NULL) return;
    if (registry->records != NULL) {
        OPENSSL_cleanse(registry->records,
                        registry->capacity * sizeof(*registry->records));
        free(registry->records);
    }
    OPENSSL_cleanse(registry, sizeof(*registry));
    free(registry);
}

bool btcF_eligibility_verify_and_record(
    btcF_eligibility_registry *registry,
    const btcF_eligibility_claim *claim,
    btcF_eligibility_proof_verifier verifier,
    void *verifier_context)
{
    size_t i;
    eligibility_record *grown;
    size_t new_capacity;

    if (registry == NULL || verifier == NULL || !claim_is_valid(claim))
        return false;

    for (i = 0u; i < registry->count; ++i) {
        if (record_matches(&registry->records[i], claim)) return false;
    }

    if (!verifier(claim, verifier_context)) return false;
    if (registry->count >= BTCF_ELIGIBILITY_MAX_RECORDS) return false;

    if (registry->count == registry->capacity) {
        new_capacity = registry->capacity == 0u
                           ? BTCF_ELIGIBILITY_INITIAL_CAPACITY
                           : registry->capacity * 2u;
        if (new_capacity > BTCF_ELIGIBILITY_MAX_RECORDS)
            new_capacity = BTCF_ELIGIBILITY_MAX_RECORDS;
        if (new_capacity > SIZE_MAX / sizeof(*registry->records)) return false;
        grown = (eligibility_record *)realloc(
            registry->records, new_capacity * sizeof(*registry->records));
        if (grown == NULL) return false;
        registry->records = grown;
        registry->capacity = new_capacity;
    }

    memcpy(registry->records[registry->count].chain_id, claim->chain_id,
           BTCF_ELIGIBILITY_ID_SIZE);
    memcpy(registry->records[registry->count].participant_id,
           claim->participant_id, BTCF_ELIGIBILITY_ID_SIZE);
    registry->records[registry->count].epoch = claim->epoch;
    ++registry->count;
    return true;
}

size_t btcF_eligibility_registry_count(
    const btcF_eligibility_registry *registry)
{
    return registry == NULL ? 0u : registry->count;
}
