#define _POSIX_C_SOURCE 200809L
#include "btcn_p2p_sync_v2.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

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

    {
        btcF_block_header genesis, one, two, collected[2];
        btcn_header_store *store;
        uint8_t hash[BTCF_BLOCK_HASH_SIZE];
        size_t count = 0u;
        char path[128];

        memset(&genesis, 0, sizeof(genesis));
        genesis.version = BTCF_BLOCK_HEADER_V1_VERSION;
        genesis.timestamp = 100u;
        assert(btcF_block_header_hash(&genesis, hash));
        (void)snprintf(path, sizeof(path), "/tmp/btcn_sync_%ld.dat",
                       (long)getpid());
        (void)unlink(path);
        store = btcn_header_store_open(path, &genesis);
        assert(store != NULL);

        one = genesis;
        one.height = 1u;
        one.timestamp = 101u;
        memcpy(one.previous_block_hash, hash, sizeof(hash));
        assert(btcn_header_store_append(store, &one));
        assert(btcF_block_header_hash(&one, hash));

        two = one;
        two.height = 2u;
        two.timestamp = 102u;
        memcpy(two.previous_block_hash, hash, sizeof(hash));
        assert(btcn_header_store_append(store, &two));

        request.start_height = 1u;
        request.max_headers = 2u;
        assert(btcn_getheaders_v2_collect(
            &request, store, collected, 2u, &count));
        assert(count == 2u);
        assert(collected[0].height == 1u);
        assert(collected[1].height == 2u);

        request.start_height = 3u;
        assert(btcn_getheaders_v2_collect(
            &request, store, collected, 2u, &count));
        assert(count == 0u);

        request.start_height = 0u;
        request.max_headers = 3u;
        assert(!btcn_getheaders_v2_collect(
            &request, store, collected, 2u, &count));
        assert(count == 0u);
        btcn_header_store_close(store);
        assert(unlink(path) == 0);
    }
    return 0;
}
