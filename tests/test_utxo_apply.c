#include "btcF_utxo.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static bool allow_input(const btcF_transaction *tx, size_t index,
                        uint64_t amount, const uint8_t *locking_data,
                        size_t locking_size, void *context)
{
    (void)tx;
    (void)index;
    static const uint8_t expected_lock[] = {0x51u, 0x21u};
    return amount == UINT64_C(500000000) && locking_data != NULL &&
           locking_size == sizeof(expected_lock) &&
           memcmp(locking_data, expected_lock, sizeof(expected_lock)) == 0 &&
           context != NULL && *(const bool *)context;
}

int main(void)
{
    uint8_t previous_id[32], result_id[32];
    const uint8_t previous_lock[] = {0x51u, 0x21u};
    btcF_tx_input input;
    btcF_tx_output output;
    btcF_transaction tx;
    btcF_utxo_ledger *ledger = btcF_utxo_ledger_create();
    uint64_t fee = 0u, amount = 0u;
    bool authorized = false;

    assert(ledger != NULL);
    memset(previous_id, 0x42, sizeof(previous_id));
    memset(&input, 0, sizeof(input));
    memcpy(input.previous_txid, previous_id, sizeof(previous_id));
    input.previous_output_index = 3u;
    input.sequence = UINT32_MAX;
    output.amount = UINT64_C(450000000);
    output.locking_data = NULL;
    output.locking_data_size = 0u;
    tx.version = 1u;
    tx.inputs = &input;
    tx.input_count = 1u;
    tx.outputs = &output;
    tx.output_count = 1u;
    tx.lock_time = 0u;

    assert(btcF_utxo_ledger_add_output(ledger, previous_id, 3u,
                                       UINT64_C(500000000), previous_lock,
                                       sizeof(previous_lock)));
    assert(!btcF_utxo_ledger_apply_transaction(ledger, &tx, allow_input,
                                                &authorized, &fee));
    assert(btcF_utxo_ledger_count(ledger) == 1u);
    assert(btcF_utxo_ledger_get(ledger, previous_id, 3u, &amount));
    assert(amount == UINT64_C(500000000));

    authorized = true;
    /* An implicit fee is forbidden by BTCN v1 zero-fee policy. */
    assert(!btcF_utxo_ledger_apply_transaction(ledger, &tx, allow_input,
                                                 &authorized, &fee));
    assert(btcF_utxo_ledger_count(ledger) == 1u);
    assert(btcF_utxo_ledger_get(ledger, previous_id, 3u, &amount));
    assert(amount == UINT64_C(500000000));

    output.amount = UINT64_C(500000000);
    assert(btcF_transaction_id(&tx, result_id));
    assert(btcF_utxo_ledger_apply_transaction(ledger, &tx, allow_input,
                                               &authorized, &fee));
    assert(fee == 0u);
    assert(!btcF_utxo_ledger_get(ledger, previous_id, 3u, &amount));
    assert(btcF_utxo_ledger_get(ledger, result_id, 0u, &amount));
    assert(amount == output.amount);
    assert(btcF_utxo_ledger_count(ledger) == 1u);

    btcF_utxo_ledger_destroy(ledger);
    puts("BTCF UTXO transaction application tests passed.");
    return 0;
}
