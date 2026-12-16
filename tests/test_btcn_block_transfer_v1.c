#include "btcn_block_transfer_v1.h"
#include "btcF_merkle.h"

#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    uint8_t previous[32], unlock[1] = {0x51u}, lock[1] = {0xacu};
    uint8_t txid[32], scratch[32], root[32], block_hash[32], request[32];
    uint8_t *wire;
    btcF_tx_input input;
    btcF_tx_output output;
    btcF_transaction tx, decoded_txs[2];
    btcF_tx_input decoded_inputs[4];
    btcF_tx_output decoded_outputs[4];
    uint8_t decoded_scripts[64];
    btcF_block_v1 block, decoded;
    size_t wire_size;

    memset(previous, 0x27, sizeof(previous));
    memset(&input, 0, sizeof(input));
    memcpy(input.previous_txid, previous, 32u);
    input.unlocking_data = unlock;
    input.unlocking_data_size = sizeof(unlock);
    input.sequence = UINT32_MAX;
    output.amount = 1000u;
    output.locking_data = lock;
    output.locking_data_size = sizeof(lock);
    tx.version = 1u;
    tx.inputs = &input;
    tx.input_count = 1u;
    tx.outputs = &output;
    tx.output_count = 1u;
    tx.lock_time = 0u;
    assert(btcF_transaction_id(&tx, txid));
    assert(btcF_merkle_root(txid, 1u, scratch, sizeof(scratch), root));

    memset(&block, 0, sizeof(block));
    block.header.version = BTCF_BLOCK_HEADER_V1_VERSION;
    block.header.height = 1u;
    block.header.timestamp = 1760000100u;
    memset(block.header.previous_block_hash, 0x33, 32u);
    memcpy(block.header.transaction_merkle_root, root, 32u);
    memset(block.header.pof_commitment, 0x55, 32u);
    block.transactions = &tx;
    block.transaction_count = 1u;
    assert(btcF_block_header_hash(&block.header, block_hash));
    assert(btcn_getblock_v1_encode(block_hash, request));
    assert(!btcn_getblock_v1_encode((const uint8_t[32]){0}, request));
    memset(request, 0, sizeof(request));
    assert(btcn_getblock_v1_encode(block_hash, request));
    assert(btcn_getblock_v1_decode(request, sizeof(request), block_hash));
    assert(!btcn_getblock_v1_decode(request, sizeof(request) - 1u, block_hash));
    /* The decoder clears its output on failure; restore the expected hash. */
    assert(btcF_block_header_hash(&block.header, block_hash));

    wire_size = btcF_block_v1_serialized_size(&block);
    wire = malloc(wire_size);
    assert(wire != NULL);
    assert(btcF_block_v1_serialize(&block, wire, wire_size));
    assert(btcn_block_response_v1_decode(
        wire, wire_size, block_hash, decoded_txs, 2u,
        decoded_inputs, 4u, decoded_outputs, 4u, decoded_scripts,
        sizeof(decoded_scripts), &decoded));
    assert(decoded.header.height == 1u && decoded.transaction_count == 1u);
    block_hash[0] ^= 1u;
    assert(!btcn_block_response_v1_decode(
        wire, wire_size, block_hash, decoded_txs, 2u,
        decoded_inputs, 4u, decoded_outputs, 4u, decoded_scripts,
        sizeof(decoded_scripts), &decoded));
    assert(decoded.transactions == NULL && decoded.transaction_count == 0u);
    free(wire);
    return 0;
}
