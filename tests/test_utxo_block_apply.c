#include "btcF_utxo.h"
#include "btcF_merkle.h"

#include <assert.h>
#include <stdint.h>
#include <string.h>

static bool authorize_all(
    const btcF_transaction *transaction, size_t input_index,
    uint64_t previous_output_amount, const uint8_t *previous_locking_data,
    size_t previous_locking_data_size, void *context)
{
    (void)transaction;
    (void)input_index;
    (void)previous_output_amount;
    (void)previous_locking_data;
    (void)previous_locking_data_size;
    (void)context;
    return true;
}

static void set_block_root(btcF_block_v1 *block)
{
    uint8_t txids[2u * 32u], scratch[2u * 32u];
    size_t i;
    assert(block->transaction_count <= 2u);
    for (i = 0u; i < block->transaction_count; ++i)
        assert(btcF_transaction_id(&block->transactions[i], txids + i * 32u));
    assert(btcF_merkle_root(txids, block->transaction_count,
                            scratch, sizeof(scratch),
                            block->header.transaction_merkle_root));
}

int main(void)
{
    uint8_t seed_txid[32], missing_txid[32], tx1_id[32];
    uint8_t seed_lock[1] = {0x51u}, output_lock[1] = {0xacu};
    uint8_t unlock[1] = {0x01u};
    btcF_tx_input input1, input2, bad_input;
    btcF_tx_output output1, output2;
    btcF_transaction transactions[2];
    btcF_block_v1 block;
    btcF_utxo_ledger *ledger, *failure_ledger;
    uint64_t total_fees = UINT64_C(999), amount = 0u;

    memset(seed_txid, 0x10, sizeof(seed_txid));
    memset(missing_txid, 0x20, sizeof(missing_txid));
    memset(&input1, 0, sizeof(input1));
    memcpy(input1.previous_txid, seed_txid, 32u);
    input1.previous_output_index = 0u;
    input1.unlocking_data = unlock;
    input1.unlocking_data_size = sizeof(unlock);
    input1.sequence = UINT32_MAX;
    output1.amount = UINT64_C(90);
    output1.locking_data = output_lock;
    output1.locking_data_size = sizeof(output_lock);
    transactions[0].version = 1u;
    transactions[0].inputs = &input1;
    transactions[0].input_count = 1u;
    transactions[0].outputs = &output1;
    transactions[0].output_count = 1u;
    transactions[0].lock_time = 0u;
    assert(btcF_transaction_id(&transactions[0], tx1_id));

    memset(&input2, 0, sizeof(input2));
    memcpy(input2.previous_txid, tx1_id, 32u);
    input2.previous_output_index = 0u;
    input2.unlocking_data = unlock;
    input2.unlocking_data_size = sizeof(unlock);
    input2.sequence = UINT32_MAX;
    output2.amount = UINT64_C(80);
    output2.locking_data = output_lock;
    output2.locking_data_size = sizeof(output_lock);
    transactions[1].version = 1u;
    transactions[1].inputs = &input2;
    transactions[1].input_count = 1u;
    transactions[1].outputs = &output2;
    transactions[1].output_count = 1u;
    transactions[1].lock_time = 0u;

    memset(&block, 0, sizeof(block));
    block.header.version = BTCF_BLOCK_HEADER_V1_VERSION;
    block.header.height = 1u;
    block.header.timestamp = UINT64_C(1760000200);
    memset(block.header.previous_block_hash, 0x33, 32u);
    block.transactions = transactions;
    block.transaction_count = 2u;
    set_block_root(&block);

    ledger = btcF_utxo_ledger_create();
    assert(ledger != NULL);
    assert(btcF_utxo_ledger_add_output(
        ledger, seed_txid, 0u, UINT64_C(100), seed_lock, sizeof(seed_lock)));
    assert(btcF_utxo_ledger_apply_block(
        ledger, &block, authorize_all, NULL, &total_fees));
    assert(total_fees == UINT64_C(20));
    assert(btcF_utxo_ledger_count(ledger) == 1u);
    assert(!btcF_utxo_ledger_get(ledger, seed_txid, 0u, &amount));
    assert(!btcF_utxo_ledger_get(ledger, tx1_id, 0u, &amount));
    {
        uint8_t tx2_id[32];
        assert(btcF_transaction_id(&transactions[1], tx2_id));
        assert(btcF_utxo_ledger_get(ledger, tx2_id, 0u, &amount));
        assert(amount == UINT64_C(80));
    }
    btcF_utxo_ledger_destroy(ledger);

    /* A late invalid transaction must roll back the earlier valid spend. */
    memset(&bad_input, 0, sizeof(bad_input));
    memcpy(bad_input.previous_txid, missing_txid, 32u);
    bad_input.previous_output_index = 7u;
    bad_input.unlocking_data = unlock;
    bad_input.unlocking_data_size = sizeof(unlock);
    bad_input.sequence = UINT32_MAX;
    transactions[1].inputs = &bad_input;
    set_block_root(&block);

    failure_ledger = btcF_utxo_ledger_create();
    assert(failure_ledger != NULL);
    assert(btcF_utxo_ledger_add_output(
        failure_ledger, seed_txid, 0u, UINT64_C(100), seed_lock,
        sizeof(seed_lock)));
    total_fees = UINT64_C(999);
    assert(!btcF_utxo_ledger_apply_block(
        failure_ledger, &block, authorize_all, NULL, &total_fees));
    assert(total_fees == UINT64_C(999));
    assert(btcF_utxo_ledger_count(failure_ledger) == 1u);
    assert(btcF_utxo_ledger_get(failure_ledger, seed_txid, 0u, &amount));
    assert(amount == UINT64_C(100));
    assert(!btcF_utxo_ledger_get(failure_ledger, tx1_id, 0u, &amount));
    btcF_utxo_ledger_destroy(failure_ledger);
    return 0;
}
