#ifndef BTCN_TESTNET_V1_H
#define BTCN_TESTNET_V1_H

#include "btcF_block.h"

#include <stdint.h>

/*
 * Bitcoin Network public development Testnet V1 identity.
 *
 * These values are network consensus/transport identity. Do not change them
 * after nodes or applications are released against this Testnet. A reset that
 * changes genesis requires a new Testnet identity and explicit versioning.
 */
#define BTCN_TESTNET_V1_NETWORK_MAGIC_HEX "42544354"
#define BTCN_TESTNET_V1_CHAIN_ID_HEX \
    "50ab5b32f3d1cdb39f02cb88dd2514f532e0803ef4a524ca22f1df37ea2a4ea9"
#define BTCN_TESTNET_V1_GENESIS_HASH_HEX \
    "b56ba9ee09f2f05318b822d75ac4650ac6e11bfbf583242bccc4e6a0accbcebb"
#define BTCN_TESTNET_V1_GENESIS_TIMESTAMP UINT64_C(1797292800)
#define BTCN_TESTNET_V1_P2P_PORT 19444u
#define BTCN_TESTNET_V1_PROTOCOL_MIN 2u
#define BTCN_TESTNET_V1_PROTOCOL_MAX 2u

static inline btcF_block_header btcn_testnet_v1_genesis_header(void)
{
    btcF_block_header header = {0};
    header.version = BTCF_BLOCK_HEADER_V1_VERSION;
    header.height = 0u;
    header.timestamp = BTCN_TESTNET_V1_GENESIS_TIMESTAMP;
    return header;
}

#endif
