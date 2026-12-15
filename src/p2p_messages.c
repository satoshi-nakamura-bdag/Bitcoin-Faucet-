#include "btcF_p2p_messages.h"

#include <string.h>

static bool supported_command(const char *command)
{
    return command != NULL &&
        (strcmp(command, "inv") == 0 ||
         strcmp(command, "getdata") == 0 ||
         strcmp(command, "notfound") == 0);
}

bool btcF_p2p_inventory_message_encode(
    const char *command, const btcF_p2p_inventory_item *items,
    size_t item_count, uint8_t *output, size_t output_size,
    size_t *written_size)
{
    if (written_size != NULL) *written_size = 0u;
    if (!supported_command(command)) return false;
    return btcF_p2p_inventory_encode(items, item_count, output,
                                     output_size, written_size);
}

bool btcF_p2p_inventory_message_decode(
    const char *command, const uint8_t *payload, size_t payload_size,
    btcF_p2p_inventory_item *items, size_t item_capacity,
    size_t *item_count)
{
    if (item_count != NULL) *item_count = 0u;
    if (!supported_command(command)) return false;
    return btcF_p2p_inventory_decode(payload, payload_size, items,
                                     item_capacity, item_count);
}

bool btcF_p2p_send_inventory_fd(
    int socket_fd, const uint8_t network_magic[BTCF_P2P_MAGIC_SIZE],
    const char *command, const btcF_p2p_inventory_item *items,
    size_t item_count, uint8_t *payload_buffer, size_t payload_buffer_size,
    uint8_t *frame_buffer, size_t frame_buffer_size)
{
    size_t payload_size = 0u;
    if (socket_fd < 0 || network_magic == NULL ||
        payload_buffer == NULL || frame_buffer == NULL ||
        !btcF_p2p_inventory_message_encode(
            command, items, item_count, payload_buffer,
            payload_buffer_size, &payload_size)) return false;
    return btcF_p2p_send_frame_fd(socket_fd, network_magic, command,
                                  payload_buffer, payload_size,
                                  frame_buffer, frame_buffer_size);
}

bool btcF_p2p_receive_inventory_fd(
    int socket_fd, const uint8_t network_magic[BTCF_P2P_MAGIC_SIZE],
    uint8_t *frame_buffer, size_t frame_buffer_size,
    char command[BTCF_P2P_COMMAND_BUFFER_SIZE],
    btcF_p2p_inventory_item *items, size_t item_capacity,
    size_t *item_count)
{
    const uint8_t *payload = NULL;
    size_t payload_size = 0u;
    if (item_count != NULL) *item_count = 0u;
    if (command != NULL) command[0] = '\0';
    if (!btcF_p2p_receive_frame_fd(
            socket_fd, network_magic, frame_buffer, frame_buffer_size,
            command, &payload, &payload_size)) return false;
    if (!btcF_p2p_inventory_message_decode(
            command, payload, payload_size, items, item_capacity,
            item_count)) {
        command[0] = '\0';
        return false;
    }
    return true;
}
