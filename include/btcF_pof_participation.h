#ifndef BTCF_POF_PARTICIPATION_H
#define BTCF_POF_PARTICIPATION_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define BTCF_POF_PARTICIPATION_ID_SIZE 32u
#define BTCF_POF_PARTICIPATION_MAX_PROOF_SIZE (64u * 1024u)

typedef struct btcF_pof_participation_registry btcF_pof_participation_registry;

typedef enum {
    BTCF_POF_ROLE_PARTICIPANT = 1,
    BTCF_POF_ROLE_NETWORK_NODE = 2
} btcF_pof_participation_role;

typedef struct {
    uint8_t chain_id[BTCF_POF_PARTICIPATION_ID_SIZE];
    uint8_t subject_id[BTCF_POF_PARTICIPATION_ID_SIZE];
    uint8_t event_id[BTCF_POF_PARTICIPATION_ID_SIZE];
    uint8_t nonce[BTCF_POF_PARTICIPATION_ID_SIZE];
    uint64_t epoch;
    btcF_pof_participation_role role;
    const uint8_t *proof;
    size_t proof_size;
} btcF_pof_participation_event;

/* The callback must validate the event against active protocol rules.
 * No VFH scale, VFD formula, share weighting, or proof format is selected here.
 */
typedef bool (*btcF_pof_participation_verifier)(
    const btcF_pof_participation_event *event,
    void *context);

btcF_pof_participation_registry *btcF_pof_participation_registry_create(void);
void btcF_pof_participation_registry_destroy(
    btcF_pof_participation_registry *registry);

/* Rejects duplicate event IDs and duplicate (subject, nonce) pairs within
 * the same chain and epoch. Registry operations are single-threaded.
 */
bool btcF_pof_participation_verify_and_record(
    btcF_pof_participation_registry *registry,
    const btcF_pof_participation_event *event,
    btcF_pof_participation_verifier verifier,
    void *verifier_context);

size_t btcF_pof_participation_registry_count(
    const btcF_pof_participation_registry *registry);

/* Deterministic, checksummed snapshot. POSIX save uses a same-directory
 * temporary file, owner-only permissions, fsync, and atomic rename.
 */
bool btcF_pof_participation_registry_save(
    const btcF_pof_participation_registry *registry,
    const char *path);

/* Loads and validates the complete snapshot; returns NULL on any error. */
btcF_pof_participation_registry *btcF_pof_participation_registry_load(
    const char *path);

#ifdef __cplusplus
}
#endif

#endif
