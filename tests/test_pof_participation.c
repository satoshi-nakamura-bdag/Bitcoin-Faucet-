#include "btcF_pof_participation.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static bool verify_test_event(const btcF_pof_participation_event *event,
                              void *context)
{
    unsigned int *calls = (unsigned int *)context;
    ++(*calls);
    return event->proof_size == 4u &&
           memcmp(event->proof, "vali", 4u) == 0;
}

int main(void)
{
    btcF_pof_participation_registry *registry =
        btcF_pof_participation_registry_create();
    btcF_pof_participation_event event;
    uint8_t proof[4] = {'v', 'a', 'l', 'i'};
    unsigned int verifier_calls = 0u;

    assert(registry != NULL);
    memset(&event, 0, sizeof(event));
    memset(event.chain_id, 0x11, sizeof(event.chain_id));
    memset(event.subject_id, 0x22, sizeof(event.subject_id));
    memset(event.event_id, 0x33, sizeof(event.event_id));
    memset(event.nonce, 0x44, sizeof(event.nonce));
    event.epoch = 3u;
    event.role = BTCF_POF_ROLE_PARTICIPANT;
    event.proof = proof;
    event.proof_size = sizeof(proof);

    assert(btcF_pof_participation_verify_and_record(
        registry, &event, verify_test_event, &verifier_calls));
    assert(verifier_calls == 1u);
    assert(btcF_pof_participation_registry_count(registry) == 1u);

    /* Replaying the same event is rejected before invoking the verifier. */
    assert(!btcF_pof_participation_verify_and_record(
        registry, &event, verify_test_event, &verifier_calls));
    assert(verifier_calls == 1u);

    /* A new event ID cannot replay the same subject nonce across roles. */
    memset(event.event_id, 0x55, sizeof(event.event_id));
    event.role = BTCF_POF_ROLE_NETWORK_NODE;
    assert(!btcF_pof_participation_verify_and_record(
        registry, &event, verify_test_event, &verifier_calls));
    assert(verifier_calls == 1u);

    /* An accepted event ID cannot be reused by a different subject. */
    memset(event.subject_id, 0x66, sizeof(event.subject_id));
    memset(event.event_id, 0x33, sizeof(event.event_id));
    memset(event.nonce, 0x77, sizeof(event.nonce));
    assert(!btcF_pof_participation_verify_and_record(
        registry, &event, verify_test_event, &verifier_calls));
    assert(verifier_calls == 1u);

    /* A fresh nonce and event ID permit a distinct event. */
    memset(event.event_id, 0x88, sizeof(event.event_id));
    assert(btcF_pof_participation_verify_and_record(
        registry, &event, verify_test_event, &verifier_calls));
    assert(verifier_calls == 2u);
    assert(btcF_pof_participation_registry_count(registry) == 2u);

    /* Invalid evidence is not recorded. */
    memset(event.event_id, 0x99, sizeof(event.event_id));
    memset(event.nonce, 0xaa, sizeof(event.nonce));
    proof[0] = 'x';
    assert(!btcF_pof_participation_verify_and_record(
        registry, &event, verify_test_event, &verifier_calls));
    assert(btcF_pof_participation_registry_count(registry) == 2u);

    btcF_pof_participation_registry_destroy(registry);
    puts("BTCF PoF participation registry tests passed.");
    return 0;
}
