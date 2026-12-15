#ifndef BTCF_P2P_INVENTORY_H
#define BTCF_P2P_INVENTORY_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define BTCF_P2P_INVENTORY_HASH_SIZE 32u
#define BTCF_P2P_INVENTORY_MAX_ITEMS 50000u
#define BTCF_P2P_INVENTORY_ITEM_SIZE 36u
typedef enum {
    BTCF_P2P_INVENTORY_TRANSACTION = 1,
    BTCF_P2P_INVENTORY_BLOCK = 2
} btcF_p2p_inventory_type;
typedef struct {
    uint32_t type;
    uint8_t hash[BTCF_P2P_INVENTORY_HASH_SIZE];
} btcF_p2p_inventory_item;
bool btcF_p2p_inventory_encode(
    const btcF_p2p_inventory_item *items, size_t item_count,
    uint8_t *output, size_t output_size, size_t *written_size);
bool btcF_p2p_inventory_decode(
    const uint8_t *payload, size_t payload_size,
    btcF_p2p_inventory_item *items, size_t item_capacity,
    size_t *item_count);
#ifdef __cplusplus
}
#endif
#endif
