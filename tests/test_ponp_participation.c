#define _POSIX_C_SOURCE 200809L
#include "btcn_ponp_participation.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

static bool verify_test_event(const btcn_ponp_participation_event *event,
                              void *context)
{
    unsigned int *calls = (unsigned int *)context;
    ++(*calls);
    return event->proof_size == 4u &&
           memcmp(event->proof, "vali", 4u) == 0;
}

int main(void)
{
    btcn_ponp_participation_registry *registry, *restored;
    btcn_ponp_participation_event event;
    uint8_t proof[4] = {'v', 'a', 'l', 'i'};
    unsigned int verifier_calls = 0u;
    char path[128];
    FILE *file;

    (void)snprintf(path, sizeof(path), "/tmp/btcn-ponp-%ld.snapshot",
                   (long)getpid());
    (void)unlink(path);
    registry = btcn_ponp_participation_registry_create();
    assert(registry != NULL);
    memset(&event, 0, sizeof(event));
    memset(event.chain_id, 0x11, sizeof(event.chain_id));
    memset(event.subject_id, 0x22, sizeof(event.subject_id));
    memset(event.event_id, 0x33, sizeof(event.event_id));
    memset(event.nonce, 0x44, sizeof(event.nonce));
    event.epoch = 3u;
    event.role = BTCN_PONP_ROLE_PARTICIPANT;
    event.proof = proof;
    event.proof_size = sizeof(proof);

    assert(btcn_ponp_participation_verify_and_record(
        registry, &event, verify_test_event, &verifier_calls));
    assert(verifier_calls == 1u);
    assert(!btcn_ponp_participation_verify_and_record(
        registry, &event, verify_test_event, &verifier_calls));
    assert(verifier_calls == 1u);

    memset(event.event_id, 0x55, 32u);
    event.role = BTCN_PONP_ROLE_NETWORK_NODE;
    assert(!btcn_ponp_participation_verify_and_record(
        registry, &event, verify_test_event, &verifier_calls));
    assert(verifier_calls == 1u);

    memset(event.subject_id, 0x66, 32u);
    memset(event.event_id, 0x33, 32u);
    memset(event.nonce, 0x77, 32u);
    assert(!btcn_ponp_participation_verify_and_record(
        registry, &event, verify_test_event, &verifier_calls));
    assert(verifier_calls == 1u);

    memset(event.event_id, 0x88, 32u);
    assert(btcn_ponp_participation_verify_and_record(
        registry, &event, verify_test_event, &verifier_calls));
    assert(btcn_ponp_participation_registry_count(registry) == 2u);

    assert(btcn_ponp_participation_registry_save(registry, path));
    restored = btcn_ponp_participation_registry_load(path);
    assert(restored != NULL);
    assert(btcn_ponp_participation_registry_count(restored) == 2u);

    /* A restored registry must still reject replay without a proof callback. */
    event.role = BTCN_PONP_ROLE_PARTICIPANT;
    assert(!btcn_ponp_participation_verify_and_record(
        restored, &event, verify_test_event, &verifier_calls));
    assert(verifier_calls == 2u);

    file = fopen(path, "r+b");
    assert(file != NULL);
    assert(fseek(file, 20L, SEEK_SET) == 0);
    {
        int byte = fgetc(file);
        assert(byte != EOF);
        assert(fseek(file, 20L, SEEK_SET) == 0);
        assert(fputc(byte ^ 0x01, file) != EOF);
    }
    assert(fclose(file) == 0);
    assert(btcn_ponp_participation_registry_load(path) == NULL);

    btcn_ponp_participation_registry_destroy(restored);
    btcn_ponp_participation_registry_destroy(registry);
    assert(unlink(path) == 0);
    puts("BNET PoNP participation persistence tests passed.");
    return 0;
}
