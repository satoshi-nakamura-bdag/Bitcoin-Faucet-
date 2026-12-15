#include "btcF_merkle.h"

#include <assert.h>
#include <stdint.h>
#include <string.h>

static void fill_id(uint8_t *id, uint8_t value)
{
    memset(id, value, BTCF_MERKLE_HASH_SIZE);
}

int main(void)
{
    uint8_t ids[3u * BTCF_MERKLE_HASH_SIZE];
    uint8_t scratch[3u * BTCF_MERKLE_HASH_SIZE];
    uint8_t root[BTCF_MERKLE_HASH_SIZE];
    static const uint8_t one_leaf_expected[BTCF_MERKLE_HASH_SIZE] = {
        0x35u, 0x59u, 0xa2u, 0x12u, 0xa1u, 0x5au, 0xbcu, 0xe5u,
        0x99u, 0xabu, 0xc5u, 0xf0u, 0x31u, 0xdeu, 0x2du, 0x88u,
        0xbf, 0x3au, 0xefu, 0xefu, 0x1au, 0x37u, 0x01u, 0xb3u,
        0x1fu, 0x56u, 0x7cu, 0x8au, 0x67u, 0xf2u, 0x69u, 0xaau
    };
    static const uint8_t two_leaf_expected[BTCF_MERKLE_HASH_SIZE] = {
        0x65u, 0xccu, 0x3du, 0xe5u, 0xe5u, 0x41u, 0x08u, 0xa9u,
        0x01u, 0x91u, 0x8cu, 0x29u, 0x53u, 0xa8u, 0x09u, 0x91u,
        0x21u, 0x66u, 0x9du, 0xbfu, 0x03u, 0xd0u, 0xb4u, 0xf0u,
        0xf7u, 0x27u, 0xa3u, 0xbfu, 0x2cu, 0x17u, 0xf8u, 0x41u
    };
    static const uint8_t three_leaf_expected[BTCF_MERKLE_HASH_SIZE] = {
        0x33u, 0xeeu, 0x46u, 0x1au, 0xaau, 0x7du, 0x1bu, 0xfeu,
        0x7au, 0x85u, 0x31u, 0x79u, 0x93u, 0x78u, 0x9eu, 0x3cu,
        0xdfu, 0x3au, 0x0au, 0xd6u, 0x9fu, 0x58u, 0xecu, 0xccu,
        0xc2u, 0x45u, 0x8eu, 0x2fu, 0x54u, 0x38u, 0x45u, 0xe6u
    };

    fill_id(ids, 0u);
    assert(btcF_merkle_root(ids, 1u, scratch, sizeof(scratch), root));
    assert(memcmp(root, one_leaf_expected, sizeof(root)) == 0);

    fill_id(ids, 1u);
    fill_id(ids + BTCF_MERKLE_HASH_SIZE, 2u);
    assert(btcF_merkle_root(ids, 2u, scratch, sizeof(scratch), root));
    assert(memcmp(root, two_leaf_expected, sizeof(root)) == 0);

    fill_id(ids + (2u * BTCF_MERKLE_HASH_SIZE), 3u);
    assert(btcF_merkle_root(ids, 3u, scratch, sizeof(scratch), root));
    assert(memcmp(root, three_leaf_expected, sizeof(root)) == 0);

    assert(!btcF_merkle_root(NULL, 1u, scratch, sizeof(scratch), root));
    assert(!btcF_merkle_root(ids, 0u, scratch, sizeof(scratch), root));
    assert(!btcF_merkle_root(ids, 3u, scratch, 95u, root));
    assert(!btcF_merkle_root(ids, 3u, NULL, sizeof(scratch), root));
    assert(!btcF_merkle_root(ids, 3u, scratch, sizeof(scratch), NULL));
    memset(root, 0xA5, sizeof(root));
    assert(!btcF_merkle_root(ids, 3u, scratch, 95u, root));
    {
        uint8_t zero_root[BTCF_MERKLE_HASH_SIZE] = {0};
        assert(memcmp(root, zero_root, sizeof(root)) == 0);
    }

    return 0;
}
