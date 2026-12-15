#include "btcF_p2p_session.h"

#include <stdlib.h>
#include <string.h>

struct btcF_p2p_session_manager {
    btcF_p2p_peer_registry *peers;
    btcF_p2p_request_tracker *requests;
};

btcF_p2p_session_manager *btcF_p2p_session_manager_create(
    size_t peer_capacity, size_t request_capacity)
{
    btcF_p2p_session_manager *manager =
        (btcF_p2p_session_manager *)calloc(1u, sizeof(*manager));
    if (manager == NULL) return NULL;
    manager->peers = btcF_p2p_peer_registry_create(peer_capacity);
    manager->requests = btcF_p2p_request_tracker_create(request_capacity);
    if (manager->peers == NULL || manager->requests == NULL) {
        btcF_p2p_peer_registry_destroy(manager->peers);
        btcF_p2p_request_tracker_destroy(manager->requests);
        free(manager);
        return NULL;
    }
    return manager;
}

void btcF_p2p_session_manager_destroy(btcF_p2p_session_manager *manager)
{
    if (manager == NULL) return;
    btcF_p2p_peer_registry_destroy(manager->peers);
    btcF_p2p_request_tracker_destroy(manager->requests);
    memset(manager, 0, sizeof(*manager));
    free(manager);
}

bool btcF_p2p_session_add_peer(
    btcF_p2p_session_manager *manager,
    const uint8_t peer_id[BTCF_P2P_PEER_ID_SIZE],
    uint32_t negotiated_version, uint64_t services, uint64_t start_height)
{
    if (manager == NULL) return false;
    return btcF_p2p_peer_add(manager->peers, peer_id, negotiated_version,
                             services, start_height);
}

bool btcF_p2p_session_remove_peer(
    btcF_p2p_session_manager *manager,
    const uint8_t peer_id[BTCF_P2P_PEER_ID_SIZE])
{
    if (manager == NULL ||
        !btcF_p2p_peer_contains(manager->peers, peer_id)) return false;
    (void)btcF_p2p_request_remove_peer(manager->requests, peer_id);
    return btcF_p2p_peer_remove(manager->peers, peer_id);
}

bool btcF_p2p_session_peer_get(
    const btcF_p2p_session_manager *manager,
    const uint8_t peer_id[BTCF_P2P_PEER_ID_SIZE],
    uint32_t *negotiated_version, uint64_t *services, uint64_t *start_height)
{
    if (manager == NULL) return false;
    return btcF_p2p_peer_get(manager->peers, peer_id, negotiated_version,
                             services, start_height);
}

bool btcF_p2p_session_track_request(
    btcF_p2p_session_manager *manager,
    const uint8_t peer_id[BTCF_P2P_PEER_ID_SIZE],
    const btcF_p2p_inventory_item *item)
{
    if (manager == NULL || !btcF_p2p_peer_contains(manager->peers, peer_id))
        return false;
    return btcF_p2p_request_track(manager->requests, peer_id, item);
}

bool btcF_p2p_session_track_request_until(
    btcF_p2p_session_manager *manager,
    const uint8_t peer_id[BTCF_P2P_PEER_ID_SIZE],
    const btcF_p2p_inventory_item *item, uint64_t deadline_tick)
{
    if (manager == NULL || !btcF_p2p_peer_contains(manager->peers, peer_id))
        return false;
    return btcF_p2p_request_track_until(manager->requests, peer_id, item,
                                        deadline_tick);
}

bool btcF_p2p_session_complete_request(
    btcF_p2p_session_manager *manager,
    const uint8_t peer_id[BTCF_P2P_PEER_ID_SIZE],
    const btcF_p2p_inventory_item *item)
{
    if (manager == NULL || !btcF_p2p_peer_contains(manager->peers, peer_id))
        return false;
    return btcF_p2p_request_complete(manager->requests, peer_id, item);
}

size_t btcF_p2p_session_expire_requests(
    btcF_p2p_session_manager *manager, uint64_t now_tick)
{
    return manager == NULL ? 0u :
        btcF_p2p_request_expire(manager->requests, now_tick);
}

size_t btcF_p2p_session_peer_count(
    const btcF_p2p_session_manager *manager)
{
    return manager == NULL ? 0u : btcF_p2p_peer_count(manager->peers);
}

size_t btcF_p2p_session_pending_request_count(
    const btcF_p2p_session_manager *manager)
{
    return manager == NULL ? 0u :
        btcF_p2p_request_tracker_count(manager->requests);
}
