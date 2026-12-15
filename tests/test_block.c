#include "btcF_block.h"

#include <assert.h>
#include <stdint.h>
#include <string.h>

static btcF_block_header make_genesis_header(void)
{
    btcF_block_header header = {0};

    header.version = BTCF_BLOCK_HEADER_V1_VERSION;
    header.height = 0u;
    header.timestamp = UINT64_C(1760000000);
    return header;
}

int main(void)
{
    btcF_block_header header = make_genesis_header();
    btcF_block_header next = {0};
    uint8_t serialized[BTCF_BLOCK_HEADER_V1_SIZE];
    uint8_t hash_a[BTCF_BLOCK_HASH_SIZE];
    uint8_t hash_b[BTCF_BLOCK_HASH_SIZE];
    static const uint8_t expected_hash[BTCF_BLOCK_HASH_SIZE] = {
        0xa4u, 0xd5u, 0x71u, 0x25u, 0xb9u, 0x8fu, 0x51u, 0x2cu,
        0x95u, 0x81u, 0x75u, 0xf9u, 0xf3u, 0x0cu, 0x56u, 0x42u,
        0x7eu, 0x46u, 0x86u, 0xa6u, 0x61u, 0x9bu, 0xd2u, 0xb7u,
        0x14u, 0x67u, 0xcdu, 0x99u, 0x4cu, 0x4du, 0xb5u, 0x2bu
    };

    assert(btcF_block_header_is_valid(&header));
    assert(btcF_block_header_serialize(
        &header, serialized, sizeof(serialized)));
    assert(serialized[0] == 1u);
    assert(serialized[1] == 0u);
    assert(serialized[4] == 0u);
    assert(serialized[12] == 0u);
    assert(btcF_block_header_hash(&header, hash_a));
    assert(btcF_block_header_hash(&header, hash_b));
    assert(memcmp(hash_a, hash_b, sizeof(hash_a)) == 0);
    assert(memcmp(hash_a, expected_hash, sizeof(hash_a)) == 0);

    header.timestamp += 1u;
    assert(btcF_block_header_hash(&header, hash_b));
    assert(memcmp(hash_a, hash_b, sizeof(hash_a)) != 0);

    header.version = 2u;
    assert(!btcF_block_header_is_valid(&header));
    assert(!btcF_block_header_serialize(
        &header, serialized, sizeof(serialized)));

    next = make_genesis_header();
    next.height = 1u;
    assert(!btcF_block_header_is_valid(&next));
    memset(next.previous_block_hash, 0x01,
           sizeof(next.previous_block_hash));
    assert(btcF_block_header_is_valid(&next));

    assert(!btcF_block_header_serialize(
        &next, serialized, BTCF_BLOCK_HEADER_V1_SIZE - 1u));
    assert(!btcF_block_header_hash(NULL, hash_a));
    assert(!btcF_block_header_hash(&next, NULL));
    memset(hash_a, 0xA5, sizeof(hash_a));
    next.version = 99u;
    assert(!btcF_block_header_hash(&next, hash_a));
    {
        uint8_t zero_hash[BTCF_BLOCK_HASH_SIZE] = {0};
        assert(memcmp(hash_a, zero_hash, sizeof(hash_a)) == 0);
    }

    return 0;
}
