#include "btcF_p2p_messages.h"

#include <assert.h>
#include <stdint.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

int main(void)
{
    const uint8_t magic[4] = {0x42u, 0x54u, 0x43u, 0x46u};
    btcF_p2p_inventory_item sent[2] = {{0}}, received[2] = {{0}};
    uint8_t payload[80], tx_frame[BTCF_P2P_HEADER_SIZE + 80u];
    uint8_t rx_frame[BTCF_P2P_HEADER_SIZE + 80u];
    size_t payload_size = 0u, received_count = 0u;
    char command[BTCF_P2P_COMMAND_BUFFER_SIZE];
    int sockets[2];

    sent[0].type = BTCF_P2P_INVENTORY_TRANSACTION;
    sent[1].type = BTCF_P2P_INVENTORY_BLOCK;
    memset(sent[0].hash, 0x11, sizeof(sent[0].hash));
    memset(sent[1].hash, 0x22, sizeof(sent[1].hash));

    assert(btcF_p2p_inventory_message_encode(
        "getdata", sent, 2u, payload, sizeof(payload), &payload_size));
    assert(payload_size == 73u);
    assert(!btcF_p2p_inventory_message_encode(
        "version", sent, 2u, payload, sizeof(payload), &payload_size));
    assert(payload_size == 0u);
    assert(!btcF_p2p_inventory_message_decode(
        "version", payload, 73u, received, 2u, &received_count));
    assert(received_count == 0u);

    assert(socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) == 0);
    assert(btcF_p2p_send_inventory_fd(
        sockets[0], magic, "inv", sent, 2u, payload, sizeof(payload),
        tx_frame, sizeof(tx_frame)));
    assert(btcF_p2p_receive_inventory_fd(
        sockets[1], magic, rx_frame, sizeof(rx_frame), command,
        received, 2u, &received_count));
    assert(strcmp(command, "inv") == 0);
    assert(received_count == 2u);
    assert(received[0].type == BTCF_P2P_INVENTORY_TRANSACTION);
    assert(received[1].type == BTCF_P2P_INVENTORY_BLOCK);
    close(sockets[0]);
    close(sockets[1]);

    assert(socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) == 0);
    assert(btcF_p2p_send_frame_fd(
        sockets[0], magic, "ping", NULL, 0u, tx_frame, sizeof(tx_frame)));
    assert(!btcF_p2p_receive_inventory_fd(
        sockets[1], magic, rx_frame, sizeof(rx_frame), command,
        received, 2u, &received_count));
    assert(command[0] == '\0' && received_count == 0u);
    close(sockets[0]);
    close(sockets[1]);
    return 0;
}
