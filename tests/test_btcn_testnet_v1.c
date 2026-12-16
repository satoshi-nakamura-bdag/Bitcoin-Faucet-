#include "btcn_testnet_v1.h"

#include <assert.h>
#include <openssl/evp.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void decode_hex(const char *hex, uint8_t *out, size_t size)
{
    size_t i;
    assert(strlen(hex) == size * 2u);
    for (i = 0u; i < size; ++i) {
        unsigned int value = 0u;
        assert(sscanf(hex + i * 2u, "%2x", &value) == 1);
        out[i] = (uint8_t)value;
    }
}

int main(void)
{
    static const uint8_t domain[] = "BTCN-TESTNET-CHAIN-ID-V1";
    btcF_block_header genesis = btcn_testnet_v1_genesis_header();
    uint8_t expected_genesis[32], expected_chain[32], actual_genesis[32];
    uint8_t chain_input[sizeof(domain) - 1u + 32u];
    uint8_t actual_chain[EVP_MAX_MD_SIZE];
    unsigned int actual_chain_size = 0u;
    uint8_t magic[4];

    decode_hex(BTCN_TESTNET_V1_NETWORK_MAGIC_HEX, magic, sizeof(magic));
    decode_hex(BTCN_TESTNET_V1_GENESIS_HASH_HEX,
               expected_genesis, sizeof(expected_genesis));
    decode_hex(BTCN_TESTNET_V1_CHAIN_ID_HEX,
               expected_chain, sizeof(expected_chain));

    assert(memcmp(magic, "BTCT", 4u) == 0);
    assert(BTCN_TESTNET_V1_P2P_PORT == 19444u);
    assert(BTCN_TESTNET_V1_PROTOCOL_MIN == 2u);
    assert(BTCN_TESTNET_V1_PROTOCOL_MAX == 2u);
    assert(btcF_block_header_is_valid(&genesis));
    assert(genesis.timestamp == UINT64_C(1797292800));
    assert(btcF_block_header_hash(&genesis, actual_genesis));
    assert(memcmp(actual_genesis, expected_genesis, 32u) == 0);

    memcpy(chain_input, domain, sizeof(domain) - 1u);
    memcpy(chain_input + sizeof(domain) - 1u, actual_genesis, 32u);
    assert(EVP_Digest(chain_input, sizeof(chain_input), actual_chain,
                      &actual_chain_size, EVP_sha256(), NULL) == 1);
    assert(actual_chain_size == 32u);
    assert(memcmp(actual_chain, expected_chain, 32u) == 0);
    return 0;
}
