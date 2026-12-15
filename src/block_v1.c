#include "btcF_block_v1.h"
#include "btcF_merkle.h"

#include <stdlib.h>
#include <string.h>

static uint32_t read_u32_le(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8u) |
           ((uint32_t)p[2] << 16u) | ((uint32_t)p[3] << 24u);
}

static void write_u32_le(uint8_t *p, uint32_t value)
{
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)(value >> 8u);
    p[2] = (uint8_t)(value >> 16u);
    p[3] = (uint8_t)(value >> 24u);
}

bool btcF_block_v1_is_well_formed(const btcF_block_v1 *block)
{
    uint8_t *txids = NULL, *scratch = NULL;
    size_t i, bytes;
    bool ok = false;

    if (block == NULL || !btcF_block_header_is_valid(&block->header) ||
        block->transactions == NULL || block->transaction_count == 0u ||
        block->transaction_count > BTCF_BLOCK_V1_MAX_TRANSACTIONS ||
        block->transaction_count > SIZE_MAX / BTCF_BLOCK_HASH_SIZE ||
        btcF_block_v1_serialized_size(block) == 0u)
        return false;

    bytes = block->transaction_count * BTCF_BLOCK_HASH_SIZE;
    txids = (uint8_t *)malloc(bytes);
    scratch = (uint8_t *)malloc(bytes);
    if (txids == NULL || scratch == NULL) goto done;

    for (i = 0u; i < block->transaction_count; ++i) {
        if (!btcF_transaction_is_well_formed(&block->transactions[i]) ||
            !btcF_transaction_id(&block->transactions[i],
                                 txids + i * BTCF_BLOCK_HASH_SIZE))
            goto done;
    }
    ok = btcF_block_transaction_root_matches(
        &block->header, txids, block->transaction_count, scratch, bytes);

done:
    free(txids);
    free(scratch);
    return ok;
}

size_t btcF_block_v1_serialized_size(const btcF_block_v1 *block)
{
    size_t total = BTCF_BLOCK_V1_PREFIX_SIZE, i;

    if (block == NULL || block->transactions == NULL ||
        block->transaction_count == 0u ||
        block->transaction_count > BTCF_BLOCK_V1_MAX_TRANSACTIONS)
        return 0u;

    for (i = 0u; i < block->transaction_count; ++i) {
        size_t tx_size = btcF_transaction_serialized_size(
            &block->transactions[i]);
        if (tx_size == 0u || tx_size > UINT32_MAX ||
            tx_size > BTCF_BLOCK_V1_MAX_SIZE - total ||
            total > BTCF_BLOCK_V1_MAX_SIZE - 4u - tx_size)
            return 0u;
        total += 4u + tx_size;
    }
    return total <= BTCF_BLOCK_V1_MAX_SIZE ? total : 0u;
}

bool btcF_block_v1_serialize(
    const btcF_block_v1 *block, uint8_t *output, size_t output_size)
{
    size_t total, offset = 0u, i;

    if (output == NULL || !btcF_block_v1_is_well_formed(block))
        return false;
    total = btcF_block_v1_serialized_size(block);
    if (total == 0u || output_size < total) return false;
    if (!btcF_block_header_serialize(
            &block->header, output, BTCF_BLOCK_HEADER_V1_SIZE))
        return false;
    offset = BTCF_BLOCK_HEADER_V1_SIZE;
    write_u32_le(output + offset, (uint32_t)block->transaction_count);
    offset += 4u;

    for (i = 0u; i < block->transaction_count; ++i) {
        size_t tx_size = btcF_transaction_serialized_size(
            &block->transactions[i]);
        write_u32_le(output + offset, (uint32_t)tx_size);
        offset += 4u;
        if (!btcF_transaction_serialize(
                &block->transactions[i], output + offset, tx_size))
            return false;
        offset += tx_size;
    }
    return offset == total;
}

bool btcF_block_v1_deserialize(
    const uint8_t *data, size_t data_size,
    btcF_transaction *transactions, size_t transaction_capacity,
    btcF_tx_input *inputs, size_t input_capacity,
    btcF_tx_output *outputs, size_t output_capacity,
    uint8_t *script_storage, size_t script_storage_size,
    btcF_block_v1 *block)
{
    btcF_block_v1 decoded;
    size_t offset = BTCF_BLOCK_HEADER_V1_SIZE, input_used = 0u;
    size_t output_used = 0u, script_used = 0u, i;
    uint32_t count;

    if (block == NULL) return false;
    memset(block, 0, sizeof(*block));
    memset(&decoded, 0, sizeof(decoded));
    if (data == NULL || data_size < BTCF_BLOCK_V1_PREFIX_SIZE ||
        data_size > BTCF_BLOCK_V1_MAX_SIZE || transactions == NULL ||
        inputs == NULL || outputs == NULL || script_storage == NULL)
        return false;
    if (!btcF_block_header_deserialize(
            data, BTCF_BLOCK_HEADER_V1_SIZE, &decoded.header))
        return false;

    count = read_u32_le(data + offset);
    offset += 4u;
    if (count == 0u || count > BTCF_BLOCK_V1_MAX_TRANSACTIONS ||
        count > transaction_capacity)
        return false;
    memset(transactions, 0, (size_t)count * sizeof(*transactions));

    for (i = 0u; i < (size_t)count; ++i) {
        uint32_t tx_size;
        size_t tx_inputs, tx_outputs, tx_scripts = 0u, j;

        if (offset > data_size || data_size - offset < 4u) goto fail;
        tx_size = read_u32_le(data + offset);
        offset += 4u;
        if (tx_size == 0u || tx_size > BTCF_TX_MAX_SIZE ||
            (size_t)tx_size > data_size - offset ||
            input_used > input_capacity || output_used > output_capacity ||
            script_used > script_storage_size)
            goto fail;

        if (!btcF_transaction_deserialize(
                data + offset, (size_t)tx_size,
                inputs + input_used, input_capacity - input_used,
                outputs + output_used, output_capacity - output_used,
                script_storage + script_used,
                script_storage_size - script_used,
                &transactions[i]))
            goto fail;

        tx_inputs = transactions[i].input_count;
        tx_outputs = transactions[i].output_count;
        for (j = 0u; j < tx_inputs; ++j) {
            if (transactions[i].inputs[j].unlocking_data_size >
                SIZE_MAX - tx_scripts) goto fail;
            tx_scripts += transactions[i].inputs[j].unlocking_data_size;
        }
        for (j = 0u; j < tx_outputs; ++j) {
            if (transactions[i].outputs[j].locking_data_size >
                SIZE_MAX - tx_scripts) goto fail;
            tx_scripts += transactions[i].outputs[j].locking_data_size;
        }
        if (tx_inputs > input_capacity - input_used ||
            tx_outputs > output_capacity - output_used ||
            tx_scripts > script_storage_size - script_used)
            goto fail;

        input_used += tx_inputs;
        output_used += tx_outputs;
        script_used += tx_scripts;
        offset += (size_t)tx_size;
    }

    if (offset != data_size) goto fail;
    decoded.transactions = transactions;
    decoded.transaction_count = (size_t)count;
    if (!btcF_block_v1_is_well_formed(&decoded)) goto fail;
    *block = decoded;
    return true;

fail:
    memset(transactions, 0, (size_t)count * sizeof(*transactions));
    memset(block, 0, sizeof(*block));
    return false;
}
