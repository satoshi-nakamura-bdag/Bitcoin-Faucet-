#include "btcF_p2p_session.h"

#include <assert.h>
#include <stdint.h>
#include <string.h>

int main(void)
{
    uint8_t peer_a[BTCF_P2P_PEER_ID_SIZE] = {0xA1u};
    uint8_t peer_b[BTCF_P2P_PEER_ID_SIZE] = {0xB2u};
    uint8_t unknown[BTCF_P2P_PEER_ID_SIZE] = {0xC3u};
    btcF_p2p_inventory_item tx = {0}, block = {0};
    uint32_t version = 0u;
    uint64_t services = 0u, height = 0u;
    btcF_p2p_session_manager *manager =
        btcF_p2p_session_manager_create(2u, 4u);

    assert(manager != NULL);
    tx.type = BTCF_P2P_INVENTORY_TRANSACTION;
    memset(tx.hash, 0x11, sizeof(tx.hash));
    block.type = BTCF_P2P_INVENTORY_BLOCK;
    memset(block.hash, 0x22, sizeof(block.hash));

    assert(!btcF_p2p_session_track_request(manager, peer_a, &tx));
    assert(btcF_p2p_session_add_peer(manager, peer_a, 2u, 7u, 100u));
    assert(btcF_p2p_session_add_peer(manager, peer_b, 2u, 3u, 90u));
    assert(!btcF_p2p_session_add_peer(manager, peer_a, 2u, 7u, 100u));
    assert(btcF_p2p_session_peer_count(manager) == 2u);

    assert(btcF_p2p_session_peer_get(manager, peer_a, &version,
                                     &services, &height));
    assert(version == 2u && services == 7u && height == 100u);
    assert(!btcF_p2p_session_peer_get(manager, unknown, &version,
                                      &services, &height));

    assert(btcF_p2p_session_track_request(manager, peer_a, &tx));
    assert(btcF_p2p_session_track_request_until(manager, peer_a, &block, 500u));
    assert(btcF_p2p_session_track_request(manager, peer_b, &tx));
    assert(btcF_p2p_session_pending_request_count(manager) == 3u);
    assert(!btcF_p2p_session_track_request(manager, unknown, &block));

    assert(btcF_p2p_session_expire_requests(manager, 499u) == 0u);
    assert(btcF_p2p_session_expire_requests(manager, 500u) == 1u);
    assert(btcF_p2p_session_pending_request_count(manager) == 2u);

    assert(btcF_p2p_session_remove_peer(manager, peer_a));
    assert(btcF_p2p_session_peer_count(manager) == 1u);
    assert(btcF_p2p_session_pending_request_count(manager) == 1u);
    assert(!btcF_p2p_session_complete_request(manager, peer_a, &tx));
    assert(btcF_p2p_session_complete_request(manager, peer_b, &tx));
    assert(btcF_p2p_session_pending_request_count(manager) == 0u);
    assert(!btcF_p2p_session_remove_peer(manager, peer_a));

    btcF_p2p_session_manager_destroy(manager);
    assert(btcF_p2p_session_manager_create(0u, 1u) == NULL);
    assert(btcF_p2p_session_manager_create(1u, 0u) == NULL);
    return 0;
}
