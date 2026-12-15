#include "btcn_peer_discovery_v1.h"

#include <assert.h>
#include <stdint.h>
#include <string.h>

int main(void)
{
    btcn_peer_address_v1 input[2], output[2];
    uint8_t payload[BTCN_ADDR_V1_MAX_PAYLOAD];
    size_t written = 0u, count = 0u;

    memset(input, 0, sizeof(input));
    input[0].timestamp = 1700000000u;
    input[0].services = 1u;
    input[0].ip[10] = 0xffu;
    input[0].ip[11] = 0xffu;
    input[0].ip[12] = 127u;
    input[0].ip[15] = 1u;
    input[0].port = 3440u;
    input[1] = input[0];
    input[1].ip[15] = 2u;
    input[1].port = 3441u;

    assert(btcn_addr_v1_encode(input, 2u, payload, sizeof(payload), &written));
    assert(written == BTCN_ADDR_V1_HEADER_SIZE + 2u * BTCN_ADDR_V1_ENTRY_SIZE);
    assert(btcn_addr_v1_decode(payload, written, 1700000001u, 300u,
                               output, 2u, &count));
    assert(count == 2u);
    assert(output[0].port == 3440u && output[1].port == 3441u);
    assert(output[0].services == 1u);
    assert(memcmp(output[1].ip, input[1].ip, BTCN_ADDR_V1_IP_SIZE) == 0);

    assert(!btcn_addr_v1_decode(payload, written - 1u, 1700000001u, 300u,
                                output, 2u, &count));
    assert(!btcn_addr_v1_decode(payload, written, 1700000001u, 300u,
                                output, 1u, &count));

    /* Invalid later entries must not partially modify decoded output. */
    payload[62] = 0u;
    payload[63] = 0u;
    count = 99u;
    assert(!btcn_addr_v1_decode(payload, written, 1700000001u, 300u,
                                output, 2u, &count));
    assert(count == 0u && output[0].port == 3440u);
    payload[62] = (uint8_t)(input[1].port & 0xffu);
    payload[63] = (uint8_t)(input[1].port >> 8u);

    input[0].port = 0u;
    memset(payload, 0xa5, sizeof(payload));
    assert(!btcn_addr_v1_encode(input, 1u, payload, sizeof(payload), &written));
    assert(payload[0] == 0xa5u);
    input[0].port = 3440u;
    input[0].timestamp = 1700001000u;
    assert(btcn_addr_v1_encode(input, 1u, payload, sizeof(payload), &written));
    assert(!btcn_addr_v1_decode(payload, written, 1700000000u, 300u,
                                output, 2u, &count));
    return 0;
}
