#ifndef BTCF_UTXO_H
#define BTCF_UTXO_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define BTCF_UTXO_HASH_SIZE 32u

typedef struct btcF_utxo_ledger btcF_utxo_ledger;

/* Create an empty in-memory UTXO set. */
btcF_utxo_ledger *btcF_utxo_ledger_create(void);
void btcF_utxo_ledger_destroy(btcF_utxo_ledger *ledger);

/* Add a previously-created output. Duplicate outpoints are rejected. */
bool btcF_utxo_ledger_add(
    btcF_utxo_ledger *ledger,
    const uint8_t txid[BTCF_UTXO_HASH_SIZE],
    uint32_t output_index,
    uint64_t amount);

/* Read an unspent output amount without modifying the set. */
bool btcF_utxo_ledger_get(
    const btcF_utxo_ledger *ledger,
    const uint8_t txid[BTCF_UTXO_HASH_SIZE],
    uint32_t output_index,
    uint64_t *amount);

/* Remove an output exactly once. */
bool btcF_utxo_ledger_spend(
    btcF_utxo_ledger *ledger,
    const uint8_t txid[BTCF_UTXO_HASH_SIZE],
    uint32_t output_index);

/* Return the number of currently stored outputs. */
size_t btcF_utxo_ledger_count(const btcF_utxo_ledger *ledger);

#ifdef __cplusplus
}
#endif

#endif
