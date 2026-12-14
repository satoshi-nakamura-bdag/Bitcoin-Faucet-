#define _POSIX_C_SOURCE 200809L
#include "btcF_p2p.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

int main(void)
{
    const uint8_t magic[4] = {0xf9u, 0xbeu, 0xb4u, 0xd9u};
    const uint8_t wrong_magic[4] = {0x0bu, 0x11u, 0x09u, 0x07u};
    const uint8_t payload[] = {0x01u, 0x02u, 0x03u, 0x04u};
    uint8_t frame[BTCF_P2P_HEADER_SIZE + sizeof(payload)];
    const uint8_t *decoded_payload = NULL;
    size_t written = 0u, decoded_size = 0u;
    char command[BTCF_P2P_COMMAND_BUFFER_SIZE];

    assert(btcF_p2p_frame_encode(magic, "ping", payload, sizeof(payload),
                                 frame, sizeof(frame), &written));
    assert(written == sizeof(frame));
    assert(btcF_p2p_frame_decode(magic, frame, written, command,
                                 &decoded_payload, &decoded_size));
    assert(strcmp(command, "ping") == 0);
    assert(decoded_size == sizeof(payload));
    assert(memcmp(decoded_payload, payload, sizeof(payload)) == 0);
    assert(!btcF_p2p_frame_decode(wrong_magic, frame, written, command,
                                  &decoded_payload, &decoded_size));

    frame[BTCF_P2P_HEADER_SIZE] ^= 0x01u;
    assert(!btcF_p2p_frame_decode(magic, frame, written, command,
                                  &decoded_payload, &decoded_size));
    assert(!btcF_p2p_frame_encode(magic, "Ping", payload, sizeof(payload),
                                  frame, sizeof(frame), &written));
    assert(!btcF_p2p_frame_encode(magic, "ping", payload,
                                  BTCF_P2P_MAX_PAYLOAD_SIZE + 1u,
                                  frame, sizeof(frame), &written));
    {
        int sockets[2];
        uint8_t send_frame[BTCF_P2P_HEADER_SIZE + sizeof(payload)];
        uint8_t receive_frame[BTCF_P2P_HEADER_SIZE + sizeof(payload)];
        const uint8_t *received = NULL;
        size_t received_size = 0u;
        char received_command[BTCF_P2P_COMMAND_BUFFER_SIZE];
        assert(socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) == 0);
        assert(btcF_p2p_send_frame_fd(
            sockets[0], magic, "pong", payload, sizeof(payload),
            send_frame, sizeof(send_frame)));
        assert(btcF_p2p_receive_frame_fd(
            sockets[1], magic, receive_frame, sizeof(receive_frame),
            received_command, &received, &received_size));
        assert(strcmp(received_command, "pong") == 0);
        assert(received_size == sizeof(payload));
        assert(memcmp(received, payload, sizeof(payload)) == 0);
        close(sockets[0]);
        close(sockets[1]);
    }
    puts("BTCF P2P frame tests passed.");
    return 0;
}
