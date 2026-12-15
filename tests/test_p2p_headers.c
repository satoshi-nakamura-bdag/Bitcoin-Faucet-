#include "btcF_p2p_headers.h"

#include <assert.h>
#include <stdint.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

static void make_chain(btcF_block_header headers[2])
{
    memset(headers, 0, 2u * sizeof(*headers));
    headers[0].version = BTCF_BLOCK_HEADER_V1_VERSION;
    headers[0].height = 0u;
    headers[0].timestamp = UINT64_C(1760000000);
    headers[1].version = BTCF_BLOCK_HEADER_V1_VERSION;
    headers[1].height = 1u;
    headers[1].timestamp = UINT64_C(1760000001);
    assert(btcF_block_header_hash(&headers[0], headers[1].previous_block_hash));
}

int main(void)
{
    const uint8_t magic[BTCF_P2P_MAGIC_SIZE] = {0x42u, 0x54u, 0x43u, 0x46u};
    btcF_block_header sent[2], received[2];
    uint8_t payload[1u + 2u * BTCF_BLOCK_HEADER_V1_SIZE];
    uint8_t tx_frame[BTCF_P2P_HEADER_SIZE + sizeof(payload)];
    uint8_t rx_frame[BTCF_P2P_HEADER_SIZE + sizeof(payload)];
    size_t payload_size = 0u, received_count = 0u;
    int sockets[2];

    make_chain(sent);
    assert(btcF_p2p_headers_encode(sent, 2u, payload, sizeof(payload),
                                   &payload_size));
    assert(payload_size == sizeof(payload));
    assert(btcF_p2p_headers_decode(payload, payload_size, received, 2u,
                                  &received_count));
    assert(received_count == 2u);
    assert(memcmp(sent, received, sizeof(sent)) == 0);
    {
        btcF_block_header tip = sent[0];
        assert(btcF_p2p_headers_extend_tip(&tip, &received[1], 1u) == true);
        tip.timestamp += 1u;
        assert(!btcF_p2p_headers_extend_tip(&tip, &received[1], 1u));
    }

    sent[1].height = 2u;
    assert(!btcF_p2p_headers_encode(sent, 2u, payload, sizeof(payload),
                                    &payload_size));
    make_chain(sent);
    payload[0] = 0xfdu;
    assert(!btcF_p2p_headers_decode(payload, payload_size, received, 2u,
                                    &received_count));
    assert(received_count == 0u);

    assert(socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) == 0);
    assert(btcF_p2p_send_headers_fd(sockets[0], magic, sent, 2u,
        payload, sizeof(payload), tx_frame, sizeof(tx_frame)));
    assert(btcF_p2p_receive_headers_fd(sockets[1], magic, rx_frame,
        sizeof(rx_frame), received, 2u, &received_count));
    assert(received_count == 2u);
    assert(memcmp(sent, received, sizeof(sent)) == 0);
    close(sockets[0]);
    close(sockets[1]);

    assert(!btcF_block_header_deserialize(payload + 1u,
        BTCF_BLOCK_HEADER_V1_SIZE - 1u, &received[0]));
    {
        btcF_block_header zero = {0};
        assert(!btcF_block_header_deserialize(NULL, 0u, &zero));
        assert(zero.version == 0u && zero.height == 0u);
    }
    return 0;
}
