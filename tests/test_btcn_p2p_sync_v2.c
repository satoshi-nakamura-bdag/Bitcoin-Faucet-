#include "btcn_p2p_sync_v2.h"

#include <assert.h>
#include <string.h>

int main(void)
{
    btcn_getheaders_v2 request = {UINT64_C(0x0102030405060708), 2000u};
    btcn_getheaders_v2 decoded;
    uint8_t payload[BTCN_P2P_GETHEADERS_V2_SIZE];

    assert(btcn_getheaders_v2_encode(&request, payload));
    assert(payload[0] == 0x08u && payload[7] == 0x01u);
    assert(payload[8] == 0xd0u && payload[9] == 0x07u);
    assert(btcn_getheaders_v2_decode(payload, sizeof(payload), &decoded));
    assert(decoded.start_height == request.start_height);
    assert(decoded.max_headers == request.max_headers);

    request.max_headers = 0u;
    assert(!btcn_getheaders_v2_encode(&request, payload));
    request.max_headers = BTCN_P2P_MAX_HEADERS_PER_RESPONSE + 1u;
    assert(!btcn_getheaders_v2_encode(&request, payload));

    request.max_headers = 1u;
    assert(btcn_getheaders_v2_encode(&request, payload));
    payload[8] = 0u; payload[9] = 0u; payload[10] = 0u; payload[11] = 0u;
    assert(!btcn_getheaders_v2_decode(payload, sizeof(payload), &decoded));
    assert(decoded.start_height == 0u && decoded.max_headers == 0u);
    assert(!btcn_getheaders_v2_decode(payload, sizeof(payload) - 1u, &decoded));
    assert(!btcn_getheaders_v2_decode(NULL, sizeof(payload), &decoded));
    return 0;
}
