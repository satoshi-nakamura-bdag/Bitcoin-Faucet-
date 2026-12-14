#include "btcF_utxo.h"
#include "btcF_supply.h"

#include <stdlib.h>
#include <string.h>

typedef struct btcF_utxo_entry {
    uint8_t txid[BTCF_UTXO_HASH_SIZE];
    uint32_t output_index;
    uint64_t amount;
    uint8_t *locking_data;
    size_t locking_data_size;
} btcF_utxo_entry;

struct btcF_utxo_ledger {
    btcF_utxo_entry *entries;
    size_t count;
    size_t capacity;
};

static size_t find_entry(const btcF_utxo_ledger *ledger,
                         const uint8_t txid[32], uint32_t output_index)
{
    size_t i;
    for (i = 0u; i < ledger->count; ++i) {
        if (ledger->entries[i].output_index == output_index &&
            memcmp(ledger->entries[i].txid, txid, 32u) == 0) return i;
    }
    return SIZE_MAX;
}

static bool reserve_entries(btcF_utxo_ledger *ledger, size_t required)
{
    btcF_utxo_entry *grown;
    size_t capacity;
    if (required <= ledger->capacity) return true;
    capacity = ledger->capacity == 0u ? 16u : ledger->capacity;
    while (capacity < required) {
        if (capacity > SIZE_MAX / 2u) { capacity = required; break; }
        capacity *= 2u;
    }
    if (capacity > SIZE_MAX / sizeof(*grown)) return false;
    grown = (btcF_utxo_entry *)realloc(ledger->entries, capacity * sizeof(*grown));
    if (grown == NULL) return false;
    ledger->entries = grown;
    ledger->capacity = capacity;
    return true;
}

btcF_utxo_ledger *btcF_utxo_ledger_create(void)
{
    return (btcF_utxo_ledger *)calloc(1u, sizeof(btcF_utxo_ledger));
}

void btcF_utxo_ledger_destroy(btcF_utxo_ledger *ledger)
{
    size_t i;
    if (ledger == NULL) return;
    for (i = 0u; i < ledger->count; ++i) free(ledger->entries[i].locking_data);
    free(ledger->entries);
    free(ledger);
}

bool btcF_utxo_ledger_add_output(btcF_utxo_ledger *ledger,
                                 const uint8_t txid[32], uint32_t output_index,
                                 uint64_t amount, const uint8_t *locking_data,
                                 size_t locking_data_size)
{
    uint8_t *copy = NULL;
    btcF_utxo_entry *entry;
    if (ledger == NULL || txid == NULL || amount == 0u ||
        amount > BTCF_MAX_SUPPLY_UNITS ||
        (locking_data == NULL && locking_data_size != 0u) ||
        find_entry(ledger, txid, output_index) != SIZE_MAX ||
        ledger->count == SIZE_MAX) return false;
    if (locking_data_size != 0u) {
        copy = (uint8_t *)malloc(locking_data_size);
        if (copy == NULL) return false;
        memcpy(copy, locking_data, locking_data_size);
    }
    if (!reserve_entries(ledger, ledger->count + 1u)) {
        free(copy);
        return false;
    }
    entry = &ledger->entries[ledger->count++];
    memset(entry, 0, sizeof(*entry));
    memcpy(entry->txid, txid, 32u);
    entry->output_index = output_index;
    entry->amount = amount;
    entry->locking_data = copy;
    entry->locking_data_size = locking_data_size;
    return true;
}

bool btcF_utxo_ledger_add(btcF_utxo_ledger *ledger,
                          const uint8_t txid[32], uint32_t output_index,
                          uint64_t amount)
{
    return btcF_utxo_ledger_add_output(ledger, txid, output_index, amount,
                                       NULL, 0u);
}

bool btcF_utxo_ledger_get(const btcF_utxo_ledger *ledger,
                          const uint8_t txid[32], uint32_t output_index,
                          uint64_t *amount)
{
    size_t index;
    if (ledger == NULL || txid == NULL || amount == NULL) return false;
    index = find_entry(ledger, txid, output_index);
    if (index == SIZE_MAX) return false;
    *amount = ledger->entries[index].amount;
    return true;
}

bool btcF_utxo_ledger_spend(btcF_utxo_ledger *ledger,
                            const uint8_t txid[32], uint32_t output_index)
{
    size_t index;
    if (ledger == NULL || txid == NULL) return false;
    index = find_entry(ledger, txid, output_index);
    if (index == SIZE_MAX) return false;
    free(ledger->entries[index].locking_data);
    --ledger->count;
    if (index != ledger->count) ledger->entries[index] = ledger->entries[ledger->count];
    return true;
}

bool btcF_utxo_ledger_apply_transaction(
    btcF_utxo_ledger *ledger, const btcF_transaction *tx,
    btcF_utxo_authorize_input_fn authorize_input, void *context,
    uint64_t *fee)
{
    uint64_t input_total = 0u, output_total = 0u;
    uint8_t txid[32];
    size_t i, required;
    uint8_t **script_copies = NULL;
    uint64_t local_fee;

    if (ledger == NULL || tx == NULL || authorize_input == NULL ||
        fee == NULL || !btcF_transaction_is_well_formed(tx) ||
        !btcF_transaction_id(tx, txid)) return false;

    for (i = 0u; i < tx->input_count; ++i) {
        size_t index = find_entry(ledger, tx->inputs[i].previous_txid,
                                  tx->inputs[i].previous_output_index);
        if (index == SIZE_MAX ||
            input_total > BTCF_MAX_SUPPLY_UNITS - ledger->entries[index].amount)
            return false;
        input_total += ledger->entries[index].amount;
        if (!authorize_input(tx, i, ledger->entries[index].amount,
                             ledger->entries[index].locking_data,
                             ledger->entries[index].locking_data_size, context))
            return false;
    }

    for (i = 0u; i < tx->output_count; ++i) {
        if (output_total > BTCF_MAX_SUPPLY_UNITS - tx->outputs[i].amount)
            return false;
        output_total += tx->outputs[i].amount;
        if (find_entry(ledger, txid, (uint32_t)i) != SIZE_MAX) return false;
    }
    if (output_total > input_total) return false;
    local_fee = input_total - output_total;

    if (tx->output_count > SIZE_MAX - ledger->count) return false;
    required = ledger->count + tx->output_count;
    script_copies = (uint8_t **)calloc(tx->output_count, sizeof(*script_copies));
    if (script_copies == NULL) return false;
    for (i = 0u; i < tx->output_count; ++i) {
        if (tx->outputs[i].locking_data_size != 0u) {
            script_copies[i] = (uint8_t *)malloc(tx->outputs[i].locking_data_size);
            if (script_copies[i] == NULL) {
                size_t j;
                for (j = 0u; j < tx->output_count; ++j) free(script_copies[j]);
                free(script_copies);
                return false;
            }
            memcpy(script_copies[i], tx->outputs[i].locking_data,
                   tx->outputs[i].locking_data_size);
        }
    }
    if (!reserve_entries(ledger, required)) {
        for (i = 0u; i < tx->output_count; ++i) free(script_copies[i]);
        free(script_copies);
        return false;
    }

    /* All validation and allocations have completed; mutations below cannot fail. */
    for (i = 0u; i < tx->input_count; ++i) {
        size_t index = find_entry(ledger, tx->inputs[i].previous_txid,
                                  tx->inputs[i].previous_output_index);
        free(ledger->entries[index].locking_data);
        --ledger->count;
        if (index != ledger->count) ledger->entries[index] = ledger->entries[ledger->count];
    }
    for (i = 0u; i < tx->output_count; ++i) {
        btcF_utxo_entry *entry = &ledger->entries[ledger->count++];
        memset(entry, 0, sizeof(*entry));
        memcpy(entry->txid, txid, 32u);
        entry->output_index = (uint32_t)i;
        entry->amount = tx->outputs[i].amount;
        entry->locking_data = script_copies[i];
        entry->locking_data_size = tx->outputs[i].locking_data_size;
        script_copies[i] = NULL;
    }
    free(script_copies);
    *fee = local_fee;
    return true;
}

size_t btcF_utxo_ledger_count(const btcF_utxo_ledger *ledger)
{
    return ledger == NULL ? 0u : ledger->count;
}
