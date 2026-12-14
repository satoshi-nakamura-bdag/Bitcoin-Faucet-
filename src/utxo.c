#include "btcF_utxo.h"
#include "btcF_supply.h"

#include <stdlib.h>
#include <string.h>

typedef struct btcF_utxo_entry {
    uint8_t txid[BTCF_UTXO_HASH_SIZE];
    uint32_t output_index;
    uint64_t amount;
} btcF_utxo_entry;

struct btcF_utxo_ledger {
    btcF_utxo_entry *entries;
    size_t count;
    size_t capacity;
};

static size_t find_entry(
    const btcF_utxo_ledger *ledger,
    const uint8_t txid[BTCF_UTXO_HASH_SIZE],
    uint32_t output_index)
{
    size_t i;
    for (i = 0u; i < ledger->count; ++i) {
        if (ledger->entries[i].output_index == output_index &&
            memcmp(ledger->entries[i].txid, txid, BTCF_UTXO_HASH_SIZE) == 0) {
            return i;
        }
    }
    return SIZE_MAX;
}

btcF_utxo_ledger *btcF_utxo_ledger_create(void)
{
    return (btcF_utxo_ledger *)calloc(1u, sizeof(btcF_utxo_ledger));
}

void btcF_utxo_ledger_destroy(btcF_utxo_ledger *ledger)
{
    if (ledger != NULL) {
        free(ledger->entries);
        free(ledger);
    }
}

bool btcF_utxo_ledger_add(
    btcF_utxo_ledger *ledger,
    const uint8_t txid[BTCF_UTXO_HASH_SIZE],
    uint32_t output_index,
    uint64_t amount)
{
    btcF_utxo_entry *grown;
    size_t next_capacity;

    if (ledger == NULL || txid == NULL || amount == 0u ||
        amount > BTCF_MAX_SUPPLY_UNITS ||
        find_entry(ledger, txid, output_index) != SIZE_MAX) {
        return false;
    }

    if (ledger->count == ledger->capacity) {
        next_capacity = ledger->capacity == 0u ? 16u : ledger->capacity * 2u;
        if (next_capacity < ledger->capacity ||
            next_capacity > SIZE_MAX / sizeof(btcF_utxo_entry)) {
            return false;
        }
        grown = (btcF_utxo_entry *)realloc(
            ledger->entries, next_capacity * sizeof(btcF_utxo_entry));
        if (grown == NULL) {
            return false;
        }
        ledger->entries = grown;
        ledger->capacity = next_capacity;
    }

    memcpy(ledger->entries[ledger->count].txid, txid, BTCF_UTXO_HASH_SIZE);
    ledger->entries[ledger->count].output_index = output_index;
    ledger->entries[ledger->count].amount = amount;
    ++ledger->count;
    return true;
}

bool btcF_utxo_ledger_get(
    const btcF_utxo_ledger *ledger,
    const uint8_t txid[BTCF_UTXO_HASH_SIZE],
    uint32_t output_index,
    uint64_t *amount)
{
    size_t index;
    if (ledger == NULL || txid == NULL || amount == NULL) {
        return false;
    }
    index = find_entry(ledger, txid, output_index);
    if (index == SIZE_MAX) {
        return false;
    }
    *amount = ledger->entries[index].amount;
    return true;
}

bool btcF_utxo_ledger_spend(
    btcF_utxo_ledger *ledger,
    const uint8_t txid[BTCF_UTXO_HASH_SIZE],
    uint32_t output_index)
{
    size_t index;
    if (ledger == NULL || txid == NULL) {
        return false;
    }
    index = find_entry(ledger, txid, output_index);
    if (index == SIZE_MAX) {
        return false;
    }
    --ledger->count;
    if (index != ledger->count) {
        ledger->entries[index] = ledger->entries[ledger->count];
    }
    return true;
}

size_t btcF_utxo_ledger_count(const btcF_utxo_ledger *ledger)
{
    return ledger == NULL ? 0u : ledger->count;
}
