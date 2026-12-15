#ifndef BTCN_PARTICIPATION_EVENT_V2_H
#define BTCN_PARTICIPATION_EVENT_V2_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define BTCN_PARTICIPATION_EVENT_ID_SIZE 32u
#define BTCN_PARTICIPATION_EVENT_COMMITMENT_SIZE 32u

typedef enum {
    BTCN_PARTICIPATION_ROLE_PARTICIPANT = 1,
    BTCN_PARTICIPATION_ROLE_NETWORK_NODE = 2
} btcn_participation_role;

/*
 * Experimental V2 event envelope used only to derive a deterministic
 * fingerprint. It is not proof of real-world participation, Sybil resistance,
 * mining work, reward entitlement, validator membership, or BFT voting power.
 */
typedef struct {
    uint8_t chain_id[BTCN_PARTICIPATION_EVENT_ID_SIZE];
    uint8_t subject_id[BTCN_PARTICIPATION_EVENT_ID_SIZE];
    uint8_t event_id[BTCN_PARTICIPATION_EVENT_ID_SIZE];
    uint8_t nonce[BTCN_PARTICIPATION_EVENT_ID_SIZE];
    uint64_t epoch;
    btcn_participation_role role;
} btcn_participation_event_v2;

/*
 * Computes a domain-separated SHA-256 fingerprint over the fixed event fields.
 * This function does not verify the event or authenticate its provenance.
 * The encoding is experimental and is not a V1 wire/storage format.
 */
bool btcn_participation_event_v2_commitment(
    const btcn_participation_event_v2 *event,
    uint8_t commitment[BTCN_PARTICIPATION_EVENT_COMMITMENT_SIZE]);

#ifdef __cplusplus
}
#endif

#endif
