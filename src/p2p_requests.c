#include "btcF_p2p_requests.h"

#include <stdlib.h>
#include <string.h>

typedef struct {
    uint8_t peer_id[BTCF_P2P_REQUEST_PEER_ID_SIZE];
    btcF_p2p_inventory_item item;
    uint64_t deadline_tick;
    bool has_deadline;
    bool active;
} request_entry;

struct btcF_p2p_request_tracker {
    request_entry *entries;
    size_t capacity;
    size_t count;
};

static bool valid_item(const btcF_p2p_inventory_item *item)
{
    return item != NULL &&
        (item->type == BTCF_P2P_INVENTORY_TRANSACTION ||
         item->type == BTCF_P2P_INVENTORY_BLOCK);
}

static bool same_item(const btcF_p2p_inventory_item *a,
                      const btcF_p2p_inventory_item *b)
{
    return a->type == b->type && memcmp(a->hash, b->hash, 32u) == 0;
}

static bool zero_peer(const uint8_t peer_id[BTCF_P2P_REQUEST_PEER_ID_SIZE])
{
    static const uint8_t zero[BTCF_P2P_REQUEST_PEER_ID_SIZE] = {0};
    return peer_id != NULL && memcmp(peer_id, zero, sizeof(zero)) == 0;
}

btcF_p2p_request_tracker *btcF_p2p_request_tracker_create(size_t capacity)
{
    btcF_p2p_request_tracker *tracker;
    if (capacity == 0u || capacity > BTCF_P2P_REQUEST_MAX_PENDING)
        return NULL;
    tracker = calloc(1u, sizeof(*tracker));
    if (tracker == NULL) return NULL;
    tracker->entries = calloc(capacity, sizeof(*tracker->entries));
    if (tracker->entries == NULL) {
        free(tracker);
        return NULL;
    }
    tracker->capacity = capacity;
    return tracker;
}

void btcF_p2p_request_tracker_destroy(btcF_p2p_request_tracker *tracker)
{
    if (tracker == NULL) return;
    if (tracker->entries != NULL) {
        memset(tracker->entries, 0,
               tracker->capacity * sizeof(*tracker->entries));
        free(tracker->entries);
    }
    memset(tracker, 0, sizeof(*tracker));
    free(tracker);
}

static bool track_internal(
    btcF_p2p_request_tracker *tracker,
    const uint8_t peer_id[BTCF_P2P_REQUEST_PEER_ID_SIZE],
    const btcF_p2p_inventory_item *item,
    bool has_deadline, uint64_t deadline_tick)
{
    size_t i, free_index = SIZE_MAX;
    if (tracker == NULL || peer_id == NULL || zero_peer(peer_id) ||
        !valid_item(item)) return false;
    for (i = 0u; i < tracker->capacity; ++i) {
        request_entry *entry = &tracker->entries[i];
        if (!entry->active) {
            if (free_index == SIZE_MAX) free_index = i;
        } else if (memcmp(entry->peer_id, peer_id,
                          BTCF_P2P_REQUEST_PEER_ID_SIZE) == 0 &&
                   same_item(&entry->item, item)) {
            return false;
        }
    }
    if (free_index == SIZE_MAX) return false;
    memcpy(tracker->entries[free_index].peer_id, peer_id,
           BTCF_P2P_REQUEST_PEER_ID_SIZE);
    tracker->entries[free_index].item = *item;
    tracker->entries[free_index].deadline_tick = deadline_tick;
    tracker->entries[free_index].has_deadline = has_deadline;
    tracker->entries[free_index].active = true;
    ++tracker->count;
    return true;
}

bool btcF_p2p_request_track(
    btcF_p2p_request_tracker *tracker,
    const uint8_t peer_id[BTCF_P2P_REQUEST_PEER_ID_SIZE],
    const btcF_p2p_inventory_item *item)
{
    return track_internal(tracker, peer_id, item, false, 0u);
}

bool btcF_p2p_request_track_until(
    btcF_p2p_request_tracker *tracker,
    const uint8_t peer_id[BTCF_P2P_REQUEST_PEER_ID_SIZE],
    const btcF_p2p_inventory_item *item, uint64_t deadline_tick)
{
    return track_internal(tracker, peer_id, item, true, deadline_tick);
}

bool btcF_p2p_request_complete(
    btcF_p2p_request_tracker *tracker,
    const uint8_t peer_id[BTCF_P2P_REQUEST_PEER_ID_SIZE],
    const btcF_p2p_inventory_item *item)
{
    size_t i;
    if (tracker == NULL || peer_id == NULL || zero_peer(peer_id) ||
        !valid_item(item)) return false;
    for (i = 0u; i < tracker->capacity; ++i) {
        request_entry *entry = &tracker->entries[i];
        if (entry->active &&
            memcmp(entry->peer_id, peer_id,
                   BTCF_P2P_REQUEST_PEER_ID_SIZE) == 0 &&
            same_item(&entry->item, item)) {
            memset(entry, 0, sizeof(*entry));
            --tracker->count;
            return true;
        }
    }
    return false;
}

size_t btcF_p2p_request_expire(
    btcF_p2p_request_tracker *tracker, uint64_t now_tick)
{
    size_t i, removed = 0u;
    if (tracker == NULL) return 0u;
    for (i = 0u; i < tracker->capacity; ++i) {
        request_entry *entry = &tracker->entries[i];
        if (entry->active && entry->has_deadline &&
            now_tick >= entry->deadline_tick) {
            memset(entry, 0, sizeof(*entry));
            ++removed;
        }
    }
    tracker->count -= removed;
    return removed;
}

size_t btcF_p2p_request_remove_peer(
    btcF_p2p_request_tracker *tracker,
    const uint8_t peer_id[BTCF_P2P_REQUEST_PEER_ID_SIZE])
{
    size_t i, removed = 0u;
    if (tracker == NULL || peer_id == NULL || zero_peer(peer_id))
        return 0u;
    for (i = 0u; i < tracker->capacity; ++i) {
        request_entry *entry = &tracker->entries[i];
        if (entry->active &&
            memcmp(entry->peer_id, peer_id,
                   BTCF_P2P_REQUEST_PEER_ID_SIZE) == 0) {
            memset(entry, 0, sizeof(*entry));
            ++removed;
        }
    }
    tracker->count -= removed;
    return removed;
}

size_t btcF_p2p_request_tracker_count(
    const btcF_p2p_request_tracker *tracker)
{
    return tracker == NULL ? 0u : tracker->count;
}
