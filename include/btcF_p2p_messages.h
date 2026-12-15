#ifndef BTCF_P2P_MESSAGES_H
#define BTCF_P2P_MESSAGES_H

#include "btcF_p2p.h"
#include "btcF_p2p_inventory.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Inventory-bearing V1 commands. These helpers encode payload semantics;
 * they do not schedule requests or assert that an advertised object exists.
 */
bool btcF_p2p_inventory_message_encode(
    const char *command,
    const btcF_p2p_inventory_item *items,
    size_t item_count,
    uint8_t *output,
    size_t output_size,
    size_t *written_size);

bool btcF_p2p_inventory_message_decode(
    const char *command,
    const uint8_t *payload,
    size_t payload_size,
    btcF_p2p_inventory_item *items,
    size_t item_capacity,
    size_t *item_count);

bool btcF_p2p_send_inventory_fd(
    int socket_fd,
    const uint8_t network_magic[BTCF_P2P_MAGIC_SIZE],
    const char *command,
    const btcF_p2p_inventory_item *items,
    size_t item_count,
    uint8_t *payload_buffer,
    size_t payload_buffer_size,
    uint8_t *frame_buffer,
    size_t frame_buffer_size);

bool btcF_p2p_receive_inventory_fd(
    int socket_fd,
    const uint8_t network_magic[BTCF_P2P_MAGIC_SIZE],
    uint8_t *frame_buffer,
    size_t frame_buffer_size,
    char command[BTCF_P2P_COMMAND_BUFFER_SIZE],
    btcF_p2p_inventory_item *items,
    size_t item_capacity,
    size_t *item_count);

#ifdef __cplusplus
}
#endif
#endif
