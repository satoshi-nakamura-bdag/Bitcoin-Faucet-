#ifndef BTCN_BLOCK_TRANSFER_V1_H
#define BTCN_BLOCK_TRANSFER_V1_H

#include "btcF_block_v1.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define BTCN_BLOCK_TRANSFER_V1_HASH_SIZE 32u

/* A getblock request is exactly one canonical block hash. */
bool btcn_getblock_v1_encode(const uint8_t block_hash[32],
                             uint8_t output[32]);
bool btcn_getblock_v1_decode(const uint8_t *payload, size_t payload_size,
                             uint8_t block_hash[32]);

/* Decode a full block response, validate its transaction Merkle root, and
 * bind it to the requested hash. All decoded storage is caller-owned.
 */
bool btcn_block_response_v1_decode(
    const uint8_t *payload, size_t payload_size,
    const uint8_t requested_hash[32],
    btcF_transaction *transactions, size_t transaction_capacity,
    btcF_tx_input *inputs, size_t input_capacity,
    btcF_tx_output *outputs, size_t output_capacity,
    uint8_t *script_storage, size_t script_storage_size,
    btcF_block_v1 *block);

#endif
