#include "btcF_p2p_peers.h"

#include <stdlib.h>
#include <string.h>

typedef struct {
    uint8_t peer_id[BTCF_P2P_PEER_ID_SIZE];
    uint32_t negotiated_version;
    uint64_t services;
    uint64_t start_height;
    bool active;
} peer_entry;

struct btcF_p2p_peer_registry {
    peer_entry *entries;
    size_t capacity;
    size_t count;
};

static bool valid_peer_id(const uint8_t peer_id[BTCF_P2P_PEER_ID_SIZE])
{
    static const uint8_t zero[BTCF_P2P_PEER_ID_SIZE] = {0};
    return peer_id != NULL && memcmp(peer_id, zero, sizeof(zero)) != 0;
}

static size_t find_peer(const btcF_p2p_peer_registry *registry,
                        const uint8_t peer_id[BTCF_P2P_PEER_ID_SIZE])
{
    size_t i;
    for (i = 0u; i < registry->capacity; ++i) {
        if (registry->entries[i].active &&
            memcmp(registry->entries[i].peer_id, peer_id,
                   BTCF_P2P_PEER_ID_SIZE) == 0)
            return i;
    }
    return SIZE_MAX;
}

btcF_p2p_peer_registry *btcF_p2p_peer_registry_create(size_t capacity)
{
    btcF_p2p_peer_registry *registry;
    if (capacity == 0u || capacity > BTCF_P2P_PEER_MAX_CONNECTIONS)
        return NULL;
    registry = calloc(1u, sizeof(*registry));
    if (registry == NULL) return NULL;
    registry->entries = calloc(capacity, sizeof(*registry->entries));
    if (registry->entries == NULL) {
        free(registry);
        return NULL;
    }
    registry->capacity = capacity;
    return registry;
}

void btcF_p2p_peer_registry_destroy(btcF_p2p_peer_registry *registry)
{
    if (registry == NULL) return;
    if (registry->entries != NULL) {
        memset(registry->entries, 0,
               registry->capacity * sizeof(*registry->entries));
        free(registry->entries);
    }
    memset(registry, 0, sizeof(*registry));
    free(registry);
}

bool btcF_p2p_peer_add(
    btcF_p2p_peer_registry *registry,
    const uint8_t peer_id[BTCF_P2P_PEER_ID_SIZE],
    uint32_t negotiated_version,
    uint64_t services,
    uint64_t start_height)
{
    size_t i;
    if (registry == NULL || !valid_peer_id(peer_id) ||
        negotiated_version == 0u || registry->count >= registry->capacity ||
        find_peer(registry, peer_id) != SIZE_MAX)
        return false;
    for (i = 0u; i < registry->capacity; ++i) {
        peer_entry *entry = &registry->entries[i];
        if (!entry->active) {
            memcpy(entry->peer_id, peer_id, BTCF_P2P_PEER_ID_SIZE);
            entry->negotiated_version = negotiated_version;
            entry->services = services;
            entry->start_height = start_height;
            entry->active = true;
            ++registry->count;
            return true;
        }
    }
    return false;
}

bool btcF_p2p_peer_remove(
    btcF_p2p_peer_registry *registry,
    const uint8_t peer_id[BTCF_P2P_PEER_ID_SIZE])
{
    size_t index;
    if (registry == NULL || !valid_peer_id(peer_id)) return false;
    index = find_peer(registry, peer_id);
    if (index == SIZE_MAX) return false;
    memset(&registry->entries[index], 0, sizeof(registry->entries[index]));
    --registry->count;
    return true;
}

bool btcF_p2p_peer_get(
    const btcF_p2p_peer_registry *registry,
    const uint8_t peer_id[BTCF_P2P_PEER_ID_SIZE],
    uint32_t *negotiated_version,
    uint64_t *services,
    uint64_t *start_height)
{
    size_t index;
    const peer_entry *entry;
    if (registry == NULL || !valid_peer_id(peer_id) ||
        negotiated_version == NULL || services == NULL || start_height == NULL)
        return false;
    index = find_peer(registry, peer_id);
    if (index == SIZE_MAX) return false;
    entry = &registry->entries[index];
    *negotiated_version = entry->negotiated_version;
    *services = entry->services;
    *start_height = entry->start_height;
    return true;
}

bool btcF_p2p_peer_contains(
    const btcF_p2p_peer_registry *registry,
    const uint8_t peer_id[BTCF_P2P_PEER_ID_SIZE])
{
    return registry != NULL && valid_peer_id(peer_id) &&
           find_peer(registry, peer_id) != SIZE_MAX;
}

size_t btcF_p2p_peer_count(const btcF_p2p_peer_registry *registry)
{
    return registry == NULL ? 0u : registry->count;
}
