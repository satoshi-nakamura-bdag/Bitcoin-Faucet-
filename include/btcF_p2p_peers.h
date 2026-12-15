#ifndef BTCF_P2P_PEERS_H
#define BTCF_P2P_PEERS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define BTCF_P2P_PEER_ID_SIZE 32u
#define BTCF_P2P_PEER_MAX_CONNECTIONS 4096u

typedef struct btcF_p2p_peer_registry btcF_p2p_peer_registry;

/* Single-threaded registry of connections whose version handshake succeeded.
 * peer_id is a fresh opaque local token, not a remote cryptographic identity.
 */
btcF_p2p_peer_registry *btcF_p2p_peer_registry_create(size_t capacity);
void btcF_p2p_peer_registry_destroy(btcF_p2p_peer_registry *registry);

bool btcF_p2p_peer_add(
    btcF_p2p_peer_registry *registry,
    const uint8_t peer_id[BTCF_P2P_PEER_ID_SIZE],
    uint32_t negotiated_version,
    uint64_t services,
    uint64_t start_height);

bool btcF_p2p_peer_remove(
    btcF_p2p_peer_registry *registry,
    const uint8_t peer_id[BTCF_P2P_PEER_ID_SIZE]);

bool btcF_p2p_peer_get(
    const btcF_p2p_peer_registry *registry,
    const uint8_t peer_id[BTCF_P2P_PEER_ID_SIZE],
    uint32_t *negotiated_version,
    uint64_t *services,
    uint64_t *start_height);

bool btcF_p2p_peer_contains(
    const btcF_p2p_peer_registry *registry,
    const uint8_t peer_id[BTCF_P2P_PEER_ID_SIZE]);

size_t btcF_p2p_peer_count(const btcF_p2p_peer_registry *registry);

#ifdef __cplusplus
}
#endif
#endif
