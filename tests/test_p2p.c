#define _POSIX_C_SOURCE 200809L
#include "btcF_p2p.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>

static void test_fragmented_stream_receive(
    const uint8_t magic[4], const uint8_t *frame, size_t frame_size,
    const uint8_t *expected_payload, size_t expected_payload_size)
{
    int sockets[2];
    pid_t child;
    int status = 0;
    uint8_t receive_frame[BTCF_P2P_HEADER_SIZE + 32u];
    const uint8_t *received = NULL;
    size_t received_size = 0u;
    char received_command[BTCF_P2P_COMMAND_BUFFER_SIZE];

    assert(frame_size <= sizeof(receive_frame));
    assert(socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) == 0);
    child = fork();
    assert(child >= 0);
    if (child == 0) {
        size_t offset;
        close(sockets[0]);
        for (offset = 0u; offset < frame_size; ++offset) {
            if (send(sockets[1], frame + offset, 1u, 0) != 1)
                _exit(2);
        }
        close(sockets[1]);
        _exit(0);
    }

    close(sockets[1]);
    assert(btcF_p2p_receive_frame_fd(
        sockets[0], magic, receive_frame, sizeof(receive_frame),
        received_command, &received, &received_size));
    assert(strcmp(received_command, "fragment") == 0);
    assert(received_size == expected_payload_size);
    if (expected_payload_size != 0u)
        assert(memcmp(received, expected_payload, expected_payload_size) == 0);
    close(sockets[0]);
    assert(waitpid(child, &status, 0) == child);
    assert(WIFEXITED(status) && WEXITSTATUS(status) == 0);
}


static void test_ping_pong_exchange(bool matching_nonce)
{
    const uint8_t magic[4] = {0x42u, 0x54u, 0x43u, 0x46u};
    const uint64_t nonce = UINT64_C(0x1020304050607080);
    int sockets[2];
    pid_t child;
    int status = 0;
    uint8_t frame[BTCF_P2P_HEADER_SIZE + 8u];
    char command[BTCF_P2P_COMMAND_BUFFER_SIZE];
    const uint8_t *payload = NULL;
    size_t payload_size = 0u;
    uint64_t response_nonce;
    size_t i;

    assert(socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) == 0);
    child = fork();
    assert(child >= 0);
    if (child == 0) {
        close(sockets[0]);
        if (!btcF_p2p_receive_frame_fd(
                sockets[1], magic, frame, sizeof(frame),
                command, &payload, &payload_size) ||
            strcmp(command, "ping") != 0 || payload_size != 8u)
            _exit(2);
        response_nonce = 0u;
        for (i = 0u; i < 8u; ++i)
            response_nonce |= (uint64_t)payload[i] << (8u * i);
        if (!matching_nonce) response_nonce++;
        for (i = 0u; i < 8u; ++i)
            frame[BTCF_P2P_HEADER_SIZE + i] =
                (uint8_t)(response_nonce >> (8u * i));
        if (!btcF_p2p_send_frame_fd(
                sockets[1], magic, "pong",
                frame + BTCF_P2P_HEADER_SIZE, 8u,
                frame, sizeof(frame)))
            _exit(3);
        close(sockets[1]);
        _exit(0);
    }
    close(sockets[1]);
    assert(btcF_p2p_ping_fd(sockets[0], magic, nonce,
                            frame, sizeof(frame)) == matching_nonce);
    close(sockets[0]);
    assert(waitpid(child, &status, 0) == child);
    assert(WIFEXITED(status) && WEXITSTATUS(status) == 0);
}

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

    /* Empty payloads are valid and use the checksum of the empty byte string. */
    {
        uint8_t empty_frame[BTCF_P2P_HEADER_SIZE];
        assert(btcF_p2p_frame_encode(magic, "ping", NULL, 0u,
                                     empty_frame, sizeof(empty_frame), &written));
        assert(written == sizeof(empty_frame));
        assert(btcF_p2p_frame_decode(magic, empty_frame, written, command,
                                     &decoded_payload, &decoded_size));
        assert(strcmp(command, "ping") == 0 && decoded_size == 0u);
    }

    /* Command padding must be canonical: non-NUL bytes cannot follow padding. */
    {
        uint8_t malformed[BTCF_P2P_HEADER_SIZE + sizeof(payload)];
        assert(btcF_p2p_frame_encode(magic, "ping", payload, sizeof(payload),
                                     malformed, sizeof(malformed), &written));
        malformed[4u + 6u] = (uint8_t)'x';
        assert(!btcF_p2p_frame_decode(magic, malformed, written, command,
                                      &decoded_payload, &decoded_size));
    }

    /* The stream reader must tolerate arbitrary TCP-style fragmentation. */
    {
        uint8_t fragmented_frame[BTCF_P2P_HEADER_SIZE + sizeof(payload)];
        assert(btcF_p2p_frame_encode(magic, "fragment", payload,
                                     sizeof(payload), fragmented_frame,
                                     sizeof(fragmented_frame), &written));
        test_fragmented_stream_receive(magic, fragmented_frame, written,
                                       payload, sizeof(payload));
    }

    /* Reject malformed commands from the header without waiting for payload bytes. */
    {
        int sockets[2];
        uint8_t header[BTCF_P2P_HEADER_SIZE] = {0};
        uint8_t receive_buffer[BTCF_P2P_HEADER_SIZE + 8u];
        const uint8_t *received = (const uint8_t *)1;
        size_t received_size = 99u;
        char received_command[BTCF_P2P_COMMAND_BUFFER_SIZE] = "stale";
        memcpy(header, magic, sizeof(magic));
        memcpy(header + 4u, "bad!", 4u);
        header[16u] = 1u;
        assert(socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) == 0);
        assert(send(sockets[0], header, sizeof(header), 0) ==
               (ssize_t)sizeof(header));
        assert(!btcF_p2p_receive_frame_fd(
            sockets[1], magic, receive_buffer, sizeof(receive_buffer),
            received_command, &received, &received_size));
        assert(received == NULL && received_size == 0u);
        assert(received_command[0] == '\0');
        close(sockets[0]);
        close(sockets[1]);
    }

    /* Truncated payloads must fail and leave all decoded outputs empty. */
    {
        int sockets[2];
        uint8_t partial_frame[BTCF_P2P_HEADER_SIZE + sizeof(payload)];
        uint8_t receive_buffer[BTCF_P2P_HEADER_SIZE + sizeof(payload)];
        const uint8_t *received = (const uint8_t *)1;
        size_t received_size = 77u, encoded_size = 0u;
        char received_command[BTCF_P2P_COMMAND_BUFFER_SIZE] = "stale";
        assert(btcF_p2p_frame_encode(magic, "ping", payload, sizeof(payload),
                                     partial_frame, sizeof(partial_frame),
                                     &encoded_size));
        assert(encoded_size == sizeof(partial_frame));
        assert(socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) == 0);
        assert(send(sockets[0], partial_frame,
                    BTCF_P2P_HEADER_SIZE + 2u, 0) ==
               (ssize_t)(BTCF_P2P_HEADER_SIZE + 2u));
        assert(shutdown(sockets[0], SHUT_WR) == 0);
        assert(!btcF_p2p_receive_frame_fd(
            sockets[1], magic, receive_buffer, sizeof(receive_buffer),
            received_command, &received, &received_size));
        assert(received == NULL && received_size == 0u);
        assert(received_command[0] == '\0');
        close(sockets[0]);
        close(sockets[1]);
    }

    /* Reject an oversized length immediately after reading the fixed header. */
    {
        int sockets[2];
        uint8_t header[BTCF_P2P_HEADER_SIZE] = {0};
        uint8_t receive_buffer[BTCF_P2P_HEADER_SIZE];
        const uint8_t *received = NULL;
        size_t received_size = 0u;
        char received_command[BTCF_P2P_COMMAND_BUFFER_SIZE];
        uint32_t oversized = BTCF_P2P_MAX_PAYLOAD_SIZE + 1u;
        size_t i;
        memcpy(header, magic, sizeof(magic));
        memcpy(header + 4u, "ping", 4u);
        for (i = 0u; i < 4u; ++i) {
            header[16u + i] = (uint8_t)(oversized & 0xffu);
            oversized >>= 8u;
        }
        assert(socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) == 0);
        assert(send(sockets[0], header, sizeof(header), 0) ==
               (ssize_t)sizeof(header));
        assert(!btcF_p2p_receive_frame_fd(
            sockets[1], magic, receive_buffer, sizeof(receive_buffer),
            received_command, &received, &received_size));
        close(sockets[0]);
        close(sockets[1]);
    }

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

    test_ping_pong_exchange(true);
    test_ping_pong_exchange(false);

    puts("BTCF P2P frame, stream, and keepalive tests passed.");
        {
        size_t written = 999u;
        assert(!btcF_p2p_frame_encode(magic, "bad-command!", NULL, 0u,
                                      frame, sizeof(frame), &written));
        assert(written == 0u);
    }

    return 0;
}
