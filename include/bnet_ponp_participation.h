#ifndef BNET_PONP_PARTICIPATION_H
#define BNET_PONP_PARTICIPATION_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define BNET_PONP_PARTICIPATION_ID_SIZE 32u
#define BNET_PONP_PARTICIPATION_MAX_PROOF_SIZE (64u * 1024u)

typedef struct bnet_ponp_participation_registry bnet_ponp_participation_registry;

typedef enum {
    BNET_PONP_ROLE_PARTICIPANT = 1,
    BNET_PONP_ROLE_NETWORK_NODE = 2
} bnet_ponp_participation_role;

typedef struct {
    uint8_t chain_id[BNET_PONP_PARTICIPATION_ID_SIZE];
    uint8_t subject_id[BNET_PONP_PARTICIPATION_ID_SIZE];
    uint8_t event_id[BNET_PONP_PARTICIPATION_ID_SIZE];
    uint8_t nonce[BNET_PONP_PARTICIPATION_ID_SIZE];
    uint64_t epoch;
    bnet_ponp_participation_role role;
    const uint8_t *proof;
    size_t proof_size;
} bnet_ponp_participation_event;

/* The callback must validate the event against active protocol rules.
 * No VFH scale, VFD formula, share weighting, or proof format is selected here.
 */
typedef bool (*bnet_ponp_participation_verifier)(
    const bnet_ponp_participation_event *event,
    void *context);

bnet_ponp_participation_registry *bnet_ponp_participation_registry_create(void);
void bnet_ponp_participation_registry_destroy(
    bnet_ponp_participation_registry *registry);

/* Rejects duplicate event IDs and duplicate (subject, nonce) pairs within
 * the same chain and epoch. Registry operations are single-threaded.
 */
bool bnet_ponp_participation_verify_and_record(
    bnet_ponp_participation_registry *registry,
    const bnet_ponp_participation_event *event,
    bnet_ponp_participation_verifier verifier,
    void *verifier_context);

size_t bnet_ponp_participation_registry_count(
    const bnet_ponp_participation_registry *registry);

/* Deterministic, checksummed snapshot. POSIX save uses a same-directory
 * temporary file, owner-only permissions, fsync, and atomic rename.
 */
bool bnet_ponp_participation_registry_save(
    const bnet_ponp_participation_registry *registry,
    const char *path);

/* Loads and validates the complete snapshot; returns NULL on any error. */
bnet_ponp_participation_registry *bnet_ponp_participation_registry_load(
    const char *path);

#ifdef __cplusplus
}
#endif

#endif
