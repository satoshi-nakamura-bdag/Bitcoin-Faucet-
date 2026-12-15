#ifndef BTCF_P2P_REQUESTS_H
#define BTCF_P2P_REQUESTS_H

#include "btcF_p2p_inventory.h"

#ifdef __cplusplus
extern "C" {
#endif

#define BTCF_P2P_REQUEST_PEER_ID_SIZE 32u
#define BTCF_P2P_REQUEST_MAX_PENDING 50000u

typedef struct btcF_p2p_request_tracker btcF_p2p_request_tracker;

btcF_p2p_request_tracker *btcF_p2p_request_tracker_create(size_t capacity);
void btcF_p2p_request_tracker_destroy(btcF_p2p_request_tracker *tracker);

/* Legacy untimed request. It remains pending until completed or peer removal. */
bool btcF_p2p_request_track(
    btcF_p2p_request_tracker *tracker,
    const uint8_t peer_id[BTCF_P2P_REQUEST_PEER_ID_SIZE],
    const btcF_p2p_inventory_item *item);

/* deadline_tick is an absolute monotonic tick supplied by the caller.
 * A request expires when now_tick >= deadline_tick.
 */
bool btcF_p2p_request_track_until(
    btcF_p2p_request_tracker *tracker,
    const uint8_t peer_id[BTCF_P2P_REQUEST_PEER_ID_SIZE],
    const btcF_p2p_inventory_item *item,
    uint64_t deadline_tick);

bool btcF_p2p_request_complete(
    btcF_p2p_request_tracker *tracker,
    const uint8_t peer_id[BTCF_P2P_REQUEST_PEER_ID_SIZE],
    const btcF_p2p_inventory_item *item);

/* Removes expired requests and returns the number removed. */
size_t btcF_p2p_request_expire(
    btcF_p2p_request_tracker *tracker, uint64_t now_tick);

size_t btcF_p2p_request_remove_peer(
    btcF_p2p_request_tracker *tracker,
    const uint8_t peer_id[BTCF_P2P_REQUEST_PEER_ID_SIZE]);

size_t btcF_p2p_request_tracker_count(
    const btcF_p2p_request_tracker *tracker);

#ifdef __cplusplus
}
#endif
#endif
