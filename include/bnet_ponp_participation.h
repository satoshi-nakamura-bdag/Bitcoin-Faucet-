#ifndef BTCN_PONP_PARTICIPATION_H
#define BTCN_PONP_PARTICIPATION_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define BTCN_PONP_PARTICIPATION_ID_SIZE 32u
#define BTCN_PONP_PARTICIPATION_MAX_PROOF_SIZE (64u * 1024u)

typedef struct btcn_ponp_participation_registry btcn_ponp_participation_registry;

typedef enum {
    BTCN_PONP_ROLE_PARTICIPANT = 1,
    BTCN_PONP_ROLE_NETWORK_NODE = 2
} btcn_ponp_participation_role;

typedef struct {
    uint8_t chain_id[BTCN_PONP_PARTICIPATION_ID_SIZE];
    uint8_t subject_id[BTCN_PONP_PARTICIPATION_ID_SIZE];
    uint8_t event_id[BTCN_PONP_PARTICIPATION_ID_SIZE];
    uint8_t nonce[BTCN_PONP_PARTICIPATION_ID_SIZE];
    uint64_t epoch;
    btcn_ponp_participation_role role;
    const uint8_t *proof;
    size_t proof_size;
} btcn_ponp_participation_event;

/* The callback must validate the event against active protocol rules.
 * No VFH scale, VFD formula, share weighting, or proof format is selected here.
 */
typedef bool (*btcn_ponp_participation_verifier)(
    const btcn_ponp_participation_event *event,
    void *context);

btcn_ponp_participation_registry *btcn_ponp_participation_registry_create(void);
void btcn_ponp_participation_registry_destroy(
    btcn_ponp_participation_registry *registry);

/* Rejects duplicate event IDs and duplicate (subject, nonce) pairs within
 * the same chain and epoch. Registry operations are single-threaded.
 */
bool btcn_ponp_participation_verify_and_record(
    btcn_ponp_participation_registry *registry,
    const btcn_ponp_participation_event *event,
    btcn_ponp_participation_verifier verifier,
    void *verifier_context);

size_t btcn_ponp_participation_registry_count(
    const btcn_ponp_participation_registry *registry);

/* Deterministic, checksummed snapshot. POSIX save uses a same-directory
 * temporary file, owner-only permissions, fsync, and atomic rename.
 */
bool btcn_ponp_participation_registry_save(
    const btcn_ponp_participation_registry *registry,
    const char *path);

/* Loads and validates the complete snapshot; returns NULL on any error. */
btcn_ponp_participation_registry *btcn_ponp_participation_registry_load(
    const char *path);

#ifdef __cplusplus
}
#endif

#endif
