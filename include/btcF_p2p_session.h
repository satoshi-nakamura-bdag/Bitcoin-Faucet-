#ifndef BTCF_P2P_SESSION_H
#define BTCF_P2P_SESSION_H

#include "btcF_p2p_peers.h"
#include "btcF_p2p_requests.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct btcF_p2p_session_manager btcF_p2p_session_manager;

/* Single-threaded coordinator for established peers and their pending requests.
 * A peer may be added only after its version/chain handshake succeeds.
 */
btcF_p2p_session_manager *btcF_p2p_session_manager_create(
    size_t peer_capacity, size_t request_capacity);
void btcF_p2p_session_manager_destroy(btcF_p2p_session_manager *manager);

bool btcF_p2p_session_add_peer(
    btcF_p2p_session_manager *manager,
    const uint8_t peer_id[BTCF_P2P_PEER_ID_SIZE],
    uint32_t negotiated_version, uint64_t services, uint64_t start_height);

/* Removes the peer and all requests assigned to that connection. */
bool btcF_p2p_session_remove_peer(
    btcF_p2p_session_manager *manager,
    const uint8_t peer_id[BTCF_P2P_PEER_ID_SIZE]);

bool btcF_p2p_session_peer_get(
    const btcF_p2p_session_manager *manager,
    const uint8_t peer_id[BTCF_P2P_PEER_ID_SIZE],
    uint32_t *negotiated_version, uint64_t *services, uint64_t *start_height);

bool btcF_p2p_session_track_request(
    btcF_p2p_session_manager *manager,
    const uint8_t peer_id[BTCF_P2P_PEER_ID_SIZE],
    const btcF_p2p_inventory_item *item);

bool btcF_p2p_session_complete_request(
    btcF_p2p_session_manager *manager,
    const uint8_t peer_id[BTCF_P2P_PEER_ID_SIZE],
    const btcF_p2p_inventory_item *item);

size_t btcF_p2p_session_peer_count(
    const btcF_p2p_session_manager *manager);
size_t btcF_p2p_session_pending_request_count(
    const btcF_p2p_session_manager *manager);

#ifdef __cplusplus
}
#endif
#endif
