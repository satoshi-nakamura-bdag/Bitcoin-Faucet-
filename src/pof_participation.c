#include "btcF_pof_participation.h"

#include <openssl/crypto.h>

#include <stdlib.h>
#include <string.h>

#define BTCF_POF_PARTICIPATION_INITIAL_CAPACITY 16u
#define BTCF_POF_PARTICIPATION_MAX_RECORDS 1000000u

typedef struct {
    uint8_t chain_id[BTCF_POF_PARTICIPATION_ID_SIZE];
    uint8_t subject_id[BTCF_POF_PARTICIPATION_ID_SIZE];
    uint8_t event_id[BTCF_POF_PARTICIPATION_ID_SIZE];
    uint8_t nonce[BTCF_POF_PARTICIPATION_ID_SIZE];
    uint64_t epoch;
    btcF_pof_participation_role role;
} participation_record;

struct btcF_pof_participation_registry {
    participation_record *records;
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

static bool event_is_valid(const btcF_pof_participation_event *event)
{
    return event != NULL &&
           bytes_are_nonzero(event->chain_id, sizeof(event->chain_id)) &&
           bytes_are_nonzero(event->subject_id, sizeof(event->subject_id)) &&
           bytes_are_nonzero(event->event_id, sizeof(event->event_id)) &&
           bytes_are_nonzero(event->nonce, sizeof(event->nonce)) &&
           (event->role == BTCF_POF_ROLE_PARTICIPANT ||
            event->role == BTCF_POF_ROLE_NETWORK_NODE) &&
           event->proof != NULL && event->proof_size != 0u &&
           event->proof_size <= BTCF_POF_PARTICIPATION_MAX_PROOF_SIZE;
}

static bool record_matches(const participation_record *record,
                           const btcF_pof_participation_event *event)
{
    bool same_scope = record->epoch == event->epoch &&
                      CRYPTO_memcmp(record->chain_id, event->chain_id,
                                    BTCF_POF_PARTICIPATION_ID_SIZE) == 0;
    bool same_event = CRYPTO_memcmp(record->event_id, event->event_id,
                                    BTCF_POF_PARTICIPATION_ID_SIZE) == 0;
    bool same_subject_nonce =
        CRYPTO_memcmp(record->subject_id, event->subject_id,
                      BTCF_POF_PARTICIPATION_ID_SIZE) == 0 &&
        CRYPTO_memcmp(record->nonce, event->nonce,
                      BTCF_POF_PARTICIPATION_ID_SIZE) == 0;
    return same_scope && (same_event || same_subject_nonce);
}

btcF_pof_participation_registry *btcF_pof_participation_registry_create(void)
{
    return (btcF_pof_participation_registry *)calloc(
        1u, sizeof(btcF_pof_participation_registry));
}

void btcF_pof_participation_registry_destroy(
    btcF_pof_participation_registry *registry)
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

bool btcF_pof_participation_verify_and_record(
    btcF_pof_participation_registry *registry,
    const btcF_pof_participation_event *event,
    btcF_pof_participation_verifier verifier,
    void *verifier_context)
{
    size_t i;
    size_t new_capacity;
    participation_record *grown;

    if (registry == NULL || verifier == NULL || !event_is_valid(event))
        return false;

    for (i = 0u; i < registry->count; ++i) {
        if (record_matches(&registry->records[i], event)) return false;
    }

    if (registry->count >= BTCF_POF_PARTICIPATION_MAX_RECORDS) return false;

    /* Verify untrusted evidence before allocating or changing registry state. */
    if (!verifier(event, verifier_context)) return false;

    if (registry->count == registry->capacity) {
        new_capacity = registry->capacity == 0u
                           ? BTCF_POF_PARTICIPATION_INITIAL_CAPACITY
                           : registry->capacity * 2u;
        if (new_capacity > BTCF_POF_PARTICIPATION_MAX_RECORDS)
            new_capacity = BTCF_POF_PARTICIPATION_MAX_RECORDS;
        if (new_capacity > SIZE_MAX / sizeof(*registry->records)) return false;
        grown = (participation_record *)realloc(
            registry->records, new_capacity * sizeof(*registry->records));
        if (grown == NULL) return false;
        registry->records = grown;
        registry->capacity = new_capacity;
    }

    memcpy(registry->records[registry->count].chain_id, event->chain_id,
           BTCF_POF_PARTICIPATION_ID_SIZE);
    memcpy(registry->records[registry->count].subject_id, event->subject_id,
           BTCF_POF_PARTICIPATION_ID_SIZE);
    memcpy(registry->records[registry->count].event_id, event->event_id,
           BTCF_POF_PARTICIPATION_ID_SIZE);
    memcpy(registry->records[registry->count].nonce, event->nonce,
           BTCF_POF_PARTICIPATION_ID_SIZE);
    registry->records[registry->count].epoch = event->epoch;
    registry->records[registry->count].role = event->role;
    ++registry->count;
    return true;
}

size_t btcF_pof_participation_registry_count(
    const btcF_pof_participation_registry *registry)
{
    return registry == NULL ? 0u : registry->count;
}
