#include "btcF_p2p_inventory.h"

#include <stdlib.h>
#include <string.h>

static size_t compact_size_length(uint64_t value)
{
    if (value < 253u) return 1u;
    if (value <= UINT64_C(0xffff)) return 3u;
    if (value <= UINT64_C(0xffffffff)) return 5u;
    return 9u;
}

static size_t write_compact(uint8_t *out, uint64_t value)
{
    size_t i;
    if (value < 253u) { out[0] = (uint8_t)value; return 1u; }
    if (value <= UINT64_C(0xffff)) {
        out[0] = 0xfdu; out[1] = (uint8_t)value;
        out[2] = (uint8_t)(value >> 8u); return 3u;
    }
    if (value <= UINT64_C(0xffffffff)) {
        out[0] = 0xfeu;
        for (i = 0u; i < 4u; ++i) out[1u + i] = (uint8_t)(value >> (8u * i));
        return 5u;
    }
    out[0] = 0xffu;
    for (i = 0u; i < 8u; ++i) out[1u + i] = (uint8_t)(value >> (8u * i));
    return 9u;
}

static bool read_compact(const uint8_t *data, size_t size, size_t *offset,
                         uint64_t *value)
{
    uint8_t marker;
    size_t i;
    if (*offset >= size) return false;
    marker = data[(*offset)++];
    if (marker < 253u) { *value = marker; return true; }
    if (marker == 253u) {
        if (size - *offset < 2u) return false;
        *value = (uint64_t)data[*offset] |
                 ((uint64_t)data[*offset + 1u] << 8u);
        *offset += 2u;
        return *value >= 253u;
    }
    if (marker == 254u) {
        if (size - *offset < 4u) return false;
        *value = 0u;
        for (i = 0u; i < 4u; ++i)
            *value |= (uint64_t)data[*offset + i] << (8u * i);
        *offset += 4u;
        return *value > UINT64_C(0xffff);
    }
    if (size - *offset < 8u) return false;
    *value = 0u;
    for (i = 0u; i < 8u; ++i)
        *value |= (uint64_t)data[*offset + i] << (8u * i);
    *offset += 8u;
    return *value > UINT64_C(0xffffffff);
}

static bool valid_type(uint32_t type)
{
    return type == BTCF_P2P_INVENTORY_TRANSACTION ||
           type == BTCF_P2P_INVENTORY_BLOCK;
}

/* Canonical order: type first, then lexicographic hash bytes. */
static int compare_items(const void *left, const void *right)
{
    const btcF_p2p_inventory_item *a = left;
    const btcF_p2p_inventory_item *b = right;
    if (a->type < b->type) return -1;
    if (a->type > b->type) return 1;
    return memcmp(a->hash, b->hash, BTCF_P2P_INVENTORY_HASH_SIZE);
}

bool btcF_p2p_inventory_encode(
    const btcF_p2p_inventory_item *items, size_t item_count,
    uint8_t *output, size_t output_size, size_t *written_size)
{
    btcF_p2p_inventory_item *sorted;
    size_t count_size, required, i, offset;
    if (written_size != NULL) *written_size = 0u;
    if (items == NULL || output == NULL || written_size == NULL ||
        item_count == 0u || item_count > BTCF_P2P_INVENTORY_MAX_ITEMS)
        return false;
    count_size = compact_size_length((uint64_t)item_count);
    required = count_size + item_count * BTCF_P2P_INVENTORY_ITEM_SIZE;
    if (output_size < required) return false;

    sorted = malloc(item_count * sizeof(*sorted));
    if (sorted == NULL) return false;
    memcpy(sorted, items, item_count * sizeof(*sorted));
    for (i = 0u; i < item_count; ++i) {
        if (!valid_type(sorted[i].type)) { free(sorted); return false; }
    }
    qsort(sorted, item_count, sizeof(*sorted), compare_items);
    for (i = 1u; i < item_count; ++i) {
        if (compare_items(&sorted[i - 1u], &sorted[i]) == 0) {
            free(sorted);
            return false;
        }
    }

    offset = write_compact(output, (uint64_t)item_count);
    for (i = 0u; i < item_count; ++i) {
        output[offset] = (uint8_t)sorted[i].type;
        output[offset + 1u] = (uint8_t)(sorted[i].type >> 8u);
        output[offset + 2u] = (uint8_t)(sorted[i].type >> 16u);
        output[offset + 3u] = (uint8_t)(sorted[i].type >> 24u);
        memcpy(output + offset + 4u, sorted[i].hash, 32u);
        offset += BTCF_P2P_INVENTORY_ITEM_SIZE;
    }
    free(sorted);
    *written_size = offset;
    return offset == required;
}

bool btcF_p2p_inventory_decode(
    const uint8_t *payload, size_t payload_size,
    btcF_p2p_inventory_item *items, size_t item_capacity, size_t *item_count)
{
    uint64_t count;
    size_t offset = 0u, i;
    if (item_count != NULL) *item_count = 0u;
    if (payload == NULL || items == NULL || item_count == NULL ||
        !read_compact(payload, payload_size, &offset, &count) || count == 0u ||
        count > BTCF_P2P_INVENTORY_MAX_ITEMS || count > item_capacity ||
        count > (uint64_t)((payload_size - offset) /
                           BTCF_P2P_INVENTORY_ITEM_SIZE) ||
        payload_size - offset != (size_t)count * BTCF_P2P_INVENTORY_ITEM_SIZE)
        return false;

    memset(items, 0, (size_t)count * sizeof(*items));
    for (i = 0u; i < (size_t)count; ++i) {
        items[i].type = (uint32_t)payload[offset] |
            ((uint32_t)payload[offset + 1u] << 8u) |
            ((uint32_t)payload[offset + 2u] << 16u) |
            ((uint32_t)payload[offset + 3u] << 24u);
        memcpy(items[i].hash, payload + offset + 4u, 32u);
        offset += BTCF_P2P_INVENTORY_ITEM_SIZE;
        if (!valid_type(items[i].type) ||
            (i > 0u && compare_items(&items[i - 1u], &items[i]) >= 0)) {
            memset(items, 0, (size_t)count * sizeof(*items));
            return false;
        }
    }
    *item_count = (size_t)count;
    return true;
}
