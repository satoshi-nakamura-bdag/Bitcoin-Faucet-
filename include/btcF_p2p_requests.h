#ifndef BTCF_P2P_REQUESTS_H
#define BTCF_P2P_REQUESTS_H

#include "btcF_p2p_inventory.h"

#ifdef __cplusplus
extern "C" {
#endif

#define BTCF_P2P_REQUEST_PEER_ID_SIZE 32u
#define BTCF_P2P_REQUEST_MAX_PENDING 50000u

typedef struct btcF_p2p_request_tracker btcF_p2p_request_tracker;

/* Single-threaded bounded tracker. peer_id is an opaque connection-scoped
 * identifier chosen by the networking layer; it is not an authenticated ID.
 */
btcF_p2p_request_tracker *btcF_p2p_request_tracker_create(size_t capacity);
void btcF_p2p_request_tracker_destroy(btcF_p2p_request_tracker *tracker);

bool btcF_p2p_request_track(
    btcF_p2p_request_tracker *tracker,
    const uint8_t peer_id[BTCF_P2P_REQUEST_PEER_ID_SIZE],
    const btcF_p2p_inventory_item *item);

bool btcF_p2p_request_complete(
    btcF_p2p_request_tracker *tracker,
    const uint8_t peer_id[BTCF_P2P_REQUEST_PEER_ID_SIZE],
    const btcF_p2p_inventory_item *item);

size_t btcF_p2p_request_remove_peer(
    btcF_p2p_request_tracker *tracker,
    const uint8_t peer_id[BTCF_P2P_REQUEST_PEER_ID_SIZE]);

size_t btcF_p2p_request_tracker_count(
    const btcF_p2p_request_tracker *tracker);

#ifdef __cplusplus
}
#endif
#endif
