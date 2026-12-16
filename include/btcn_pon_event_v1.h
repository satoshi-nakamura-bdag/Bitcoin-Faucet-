#ifndef BTCN_PON_EVENT_V1_H
#define BTCN_PON_EVENT_V1_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define BTCN_PON_HASH_SIZE 32u
#define BTCN_PON_PUBLIC_KEY_SIZE 32u
#define BTCN_PON_SIGNATURE_SIZE 64u
#define BTCN_PON_EVENT_WIRE_SIZE 265u

typedef struct {
    uint8_t chain_id[32];
    uint8_t participant_id[32];
    uint8_t event_id[32];
    uint8_t nonce[32];
    uint64_t epoch;
    uint8_t role;
    uint8_t evidence_hash[32];
    uint8_t public_key[32];
    uint8_t signature[64];
} btcn_pon_event_v1;

/* participant_id is SHA-256(public_key); this proves key possession only,
 * not unique-device identity or Sybil resistance.
 */
bool btcn_pon_event_v1_sign(btcn_pon_event_v1 *event,
                            const uint8_t private_seed[32]);
bool btcn_pon_event_v1_verify(const btcn_pon_event_v1 *event,
                              const uint8_t expected_chain_id[32],
                              uint64_t minimum_epoch,
                              uint64_t maximum_epoch);
bool btcn_pon_event_v1_encode(const btcn_pon_event_v1 *event,
                              uint8_t output[BTCN_PON_EVENT_WIRE_SIZE]);
bool btcn_pon_event_v1_decode(const uint8_t *input, size_t input_size,
                              const uint8_t expected_chain_id[32],
                              uint64_t minimum_epoch,
                              uint64_t maximum_epoch,
                              btcn_pon_event_v1 *event);

#ifdef __cplusplus
}
#endif
#endif
