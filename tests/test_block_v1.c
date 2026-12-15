#include "btcF_block_v1.h"
#include "btcF_merkle.h"

#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    uint8_t previous_txid[32], unlocking[2] = {0x11u, 0x22u};
    uint8_t locking[2] = {0x51u, 0xacu};
    uint8_t txid[32], merkle_scratch[32], root[32];
    uint8_t *encoded;
    btcF_tx_input input;
    btcF_tx_output output;
    btcF_transaction transaction;
    btcF_block_v1 block, decoded;
    btcF_tx_input decoded_inputs[4];
    btcF_tx_output decoded_outputs[4];
    btcF_transaction decoded_transactions[2];
    uint8_t decoded_scripts[64];
    size_t encoded_size;

    memset(previous_txid, 0x42, sizeof(previous_txid));
    memset(&input, 0, sizeof(input));
    memcpy(input.previous_txid, previous_txid, sizeof(previous_txid));
    input.previous_output_index = 3u;
    input.unlocking_data = unlocking;
    input.unlocking_data_size = sizeof(unlocking);
    input.sequence = UINT32_MAX;
    output.amount = UINT64_C(250000000);
    output.locking_data = locking;
    output.locking_data_size = sizeof(locking);
    transaction.version = 1u;
    transaction.inputs = &input;
    transaction.input_count = 1u;
    transaction.outputs = &output;
    transaction.output_count = 1u;
    transaction.lock_time = 0u;

    assert(btcF_transaction_id(&transaction, txid));
    assert(btcF_merkle_root(txid, 1u, merkle_scratch,
                            sizeof(merkle_scratch), root));
    memset(&block, 0, sizeof(block));
    block.header.version = BTCF_BLOCK_HEADER_V1_VERSION;
    block.header.height = 1u;
    block.header.timestamp = UINT64_C(1760000100);
    memset(block.header.previous_block_hash, 0x33,
           sizeof(block.header.previous_block_hash));
    memcpy(block.header.transaction_merkle_root, root, sizeof(root));
    memset(block.header.pof_commitment, 0x55,
           sizeof(block.header.pof_commitment));
    block.transactions = &transaction;
    block.transaction_count = 1u;

    assert(btcF_block_v1_is_well_formed(&block));
    encoded_size = btcF_block_v1_serialized_size(&block);
    assert(encoded_size == BTCF_BLOCK_V1_PREFIX_SIZE + 4u +
                           btcF_transaction_serialized_size(&transaction));
    encoded = (uint8_t *)malloc(encoded_size + 1u);
    assert(encoded != NULL);
    assert(btcF_block_v1_serialize(&block, encoded, encoded_size));
    assert(!btcF_block_v1_serialize(&block, encoded, encoded_size - 1u));

    memset(&decoded, 0xa5, sizeof(decoded));
    assert(btcF_block_v1_deserialize(
        encoded, encoded_size, decoded_transactions, 2u,
        decoded_inputs, 4u, decoded_outputs, 4u,
        decoded_scripts, sizeof(decoded_scripts), &decoded));
    assert(decoded.transaction_count == 1u);
    assert(decoded.header.height == block.header.height);
    assert(decoded.transactions[0].input_count == 1u);
    assert(decoded.transactions[0].output_count == 1u);
    assert(memcmp(decoded.transactions[0].inputs[0].unlocking_data,
                  unlocking, sizeof(unlocking)) == 0);
    assert(memcmp(decoded.transactions[0].outputs[0].locking_data,
                  locking, sizeof(locking)) == 0);
    assert(decoded.transactions[0].outputs[0].amount == output.amount);

    assert(!btcF_block_v1_deserialize(
        encoded, encoded_size - 1u, decoded_transactions, 2u,
        decoded_inputs, 4u, decoded_outputs, 4u,
        decoded_scripts, sizeof(decoded_scripts), &decoded));
    assert(decoded.transactions == NULL && decoded.transaction_count == 0u);
    assert(!btcF_block_v1_deserialize(
        encoded, encoded_size, decoded_transactions, 0u,
        decoded_inputs, 4u, decoded_outputs, 4u,
        decoded_scripts, sizeof(decoded_scripts), &decoded));

    encoded[encoded_size] = 0u;
    assert(!btcF_block_v1_deserialize(
        encoded, encoded_size + 1u, decoded_transactions, 2u,
        decoded_inputs, 4u, decoded_outputs, 4u,
        decoded_scripts, sizeof(decoded_scripts), &decoded));

    block.header.transaction_merkle_root[0] ^= 1u;
    assert(!btcF_block_v1_is_well_formed(&block));
    block.header.transaction_merkle_root[0] ^= 1u;
    assert(btcF_block_v1_is_well_formed(&block));

    free(encoded);
    return 0;
}
