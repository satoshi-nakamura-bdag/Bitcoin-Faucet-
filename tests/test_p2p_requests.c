#include "btcF_p2p_requests.h"

#include <assert.h>
#include <stdint.h>
#include <string.h>

int main(void)
{
    uint8_t peer_a[BTCF_P2P_REQUEST_PEER_ID_SIZE] = {1u};
    uint8_t peer_b[BTCF_P2P_REQUEST_PEER_ID_SIZE] = {2u};
    uint8_t zero_peer[BTCF_P2P_REQUEST_PEER_ID_SIZE] = {0};
    btcF_p2p_inventory_item tx = {0}, block = {0};
    btcF_p2p_request_tracker *tracker =
        btcF_p2p_request_tracker_create(3u);

    assert(tracker != NULL);
    tx.type = BTCF_P2P_INVENTORY_TRANSACTION;
    memset(tx.hash, 0x31, sizeof(tx.hash));
    block.type = BTCF_P2P_INVENTORY_BLOCK;
    memset(block.hash, 0x42, sizeof(block.hash));

    assert(!btcF_p2p_request_track(tracker, zero_peer, &tx));
    assert(!btcF_p2p_request_track(tracker, peer_a, NULL));
    assert(btcF_p2p_request_track(tracker, peer_a, &tx));
    assert(!btcF_p2p_request_track(tracker, peer_a, &tx));
    assert(btcF_p2p_request_track(tracker, peer_b, &tx));
    assert(btcF_p2p_request_track_until(tracker, peer_a, &block, 100u));
    assert(!btcF_p2p_request_track(tracker, peer_a, &block));
    assert(btcF_p2p_request_tracker_count(tracker) == 3u);

    assert(btcF_p2p_request_expire(tracker, 99u) == 0u);
    assert(btcF_p2p_request_expire(tracker, 100u) == 1u);
    assert(btcF_p2p_request_tracker_count(tracker) == 2u);
    assert(!btcF_p2p_request_complete(tracker, peer_a, &block));

    assert(!btcF_p2p_request_complete(tracker, peer_b, &block));
    assert(btcF_p2p_request_complete(tracker, peer_a, &tx));
    assert(btcF_p2p_request_tracker_count(tracker) == 1u);
    assert(btcF_p2p_request_remove_peer(tracker, peer_b) == 1u);
    assert(btcF_p2p_request_tracker_count(tracker) == 0u);
    assert(btcF_p2p_request_remove_peer(tracker, peer_b) == 0u);

    btcF_p2p_request_tracker_destroy(tracker);
    assert(btcF_p2p_request_tracker_create(0u) == NULL);
    assert(btcF_p2p_request_tracker_create(
        BTCF_P2P_REQUEST_MAX_PENDING + 1u) == NULL);
    return 0;
}
