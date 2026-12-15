#include "btcF_p2p_peers.h"

#include <assert.h>
#include <stdint.h>

int main(void)
{
    uint8_t peer_a[BTCF_P2P_PEER_ID_SIZE] = {0x11u};
    uint8_t peer_b[BTCF_P2P_PEER_ID_SIZE] = {0x22u};
    uint8_t zero[BTCF_P2P_PEER_ID_SIZE] = {0};
    uint32_t version = 0u;
    uint64_t services = 0u, height = 0u;
    btcF_p2p_peer_registry *registry = btcF_p2p_peer_registry_create(1u);

    assert(registry != NULL);
    assert(!btcF_p2p_peer_add(registry, zero, 1u, 0u, 0u));
    assert(!btcF_p2p_peer_add(registry, peer_a, 0u, 0u, 0u));
    assert(btcF_p2p_peer_add(registry, peer_a, 2u, 5u, 123u));
    assert(btcF_p2p_peer_count(registry) == 1u);
    assert(btcF_p2p_peer_contains(registry, peer_a));
    assert(!btcF_p2p_peer_add(registry, peer_a, 2u, 5u, 123u));
    assert(!btcF_p2p_peer_add(registry, peer_b, 2u, 0u, 0u));
    assert(btcF_p2p_peer_get(registry, peer_a, &version, &services, &height));
    assert(version == 2u && services == 5u && height == 123u);
    assert(!btcF_p2p_peer_get(registry, peer_b, &version, &services, &height));
    assert(btcF_p2p_peer_remove(registry, peer_a));
    assert(!btcF_p2p_peer_contains(registry, peer_a));
    assert(!btcF_p2p_peer_remove(registry, peer_a));
    assert(btcF_p2p_peer_add(registry, peer_b, 3u, 1u, 456u));
    assert(btcF_p2p_peer_count(registry) == 1u);
    btcF_p2p_peer_registry_destroy(registry);
    assert(btcF_p2p_peer_registry_create(0u) == NULL);
    assert(btcF_p2p_peer_registry_create(
        BTCF_P2P_PEER_MAX_CONNECTIONS + 1u) == NULL);
    return 0;
}
