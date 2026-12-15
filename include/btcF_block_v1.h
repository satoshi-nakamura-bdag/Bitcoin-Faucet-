#ifndef BTCF_BLOCK_V1_H
#define BTCF_BLOCK_V1_H

#include "btcF_block.h"
#include "btcF_transaction.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define BTCF_BLOCK_V1_MAX_TRANSACTIONS 4096u
#define BTCF_BLOCK_V1_MAX_SIZE (4u * 1024u * 1024u)
#define BTCF_BLOCK_V1_PREFIX_SIZE (BTCF_BLOCK_HEADER_V1_SIZE + 4u)

/* Bounded transport representation. This is not, by itself, a consensus
 * validity decision: subsidy, scripts, PoNP evidence, timestamps, and BFT
 * finality are checked by later protocol layers.
 */
typedef struct btcF_block_v1 {
    btcF_block_header header;
    const btcF_transaction *transactions;
    size_t transaction_count;
} btcF_block_v1;

/* Structural and transaction-Merkle validation for the canonical V1 envelope. */
bool btcF_block_v1_is_well_formed(const btcF_block_v1 *block);
size_t btcF_block_v1_serialized_size(const btcF_block_v1 *block);
bool btcF_block_v1_serialize(
    const btcF_block_v1 *block, uint8_t *output, size_t output_size);

/* Decode into caller-owned arrays. Input/output arrays and script storage are
 * shared across transactions; decoded transaction pointers refer into them.
 * The destination block is cleared on failure. No memory is allocated for
 * decoded transactions by this function.
 */
bool btcF_block_v1_deserialize(
    const uint8_t *data, size_t data_size,
    btcF_transaction *transactions, size_t transaction_capacity,
    btcF_tx_input *inputs, size_t input_capacity,
    btcF_tx_output *outputs, size_t output_capacity,
    uint8_t *script_storage, size_t script_storage_size,
    btcF_block_v1 *block);

#ifdef __cplusplus
}
#endif
#endif
