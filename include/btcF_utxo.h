#ifndef BTCF_UTXO_H
#define BTCF_UTXO_H

#include "btcF_transaction.h"
#include "btcF_block_v1.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define BTCF_UTXO_HASH_SIZE 32u

typedef struct btcF_utxo_ledger btcF_utxo_ledger;

/* Authorization callback must validate the input's unlocking data against
 * the referenced output's locking data and the transaction signing rules.
 * This layer does not define a script language or signature-hash algorithm.
 */
typedef bool (*btcF_utxo_authorize_input_fn)(
    const btcF_transaction *transaction,
    size_t input_index,
    uint64_t previous_output_amount,
    const uint8_t *previous_locking_data,
    size_t previous_locking_data_size,
    void *context);

btcF_utxo_ledger *btcF_utxo_ledger_create(void);
void btcF_utxo_ledger_destroy(btcF_utxo_ledger *ledger);

bool btcF_utxo_ledger_add(
    btcF_utxo_ledger *ledger,
    const uint8_t txid[BTCF_UTXO_HASH_SIZE],
    uint32_t output_index,
    uint64_t amount);

/* Add an output with opaque locking data for the authorization callback. */
bool btcF_utxo_ledger_add_output(
    btcF_utxo_ledger *ledger,
    const uint8_t txid[BTCF_UTXO_HASH_SIZE],
    uint32_t output_index,
    uint64_t amount,
    const uint8_t *locking_data,
    size_t locking_data_size);

bool btcF_utxo_ledger_get(
    const btcF_utxo_ledger *ledger,
    const uint8_t txid[BTCF_UTXO_HASH_SIZE],
    uint32_t output_index,
    uint64_t *amount);

bool btcF_utxo_ledger_spend(
    btcF_utxo_ledger *ledger,
    const uint8_t txid[BTCF_UTXO_HASH_SIZE],
    uint32_t output_index);

/* Validate values and authorizations, then atomically replace spent outputs
 * with transaction outputs in this in-memory ledger. Returns the fee.
 * This is not persistent, script-complete, block, or consensus validation.
 */
bool btcF_utxo_ledger_apply_transaction(
    btcF_utxo_ledger *ledger,
    const btcF_transaction *transaction,
    btcF_utxo_authorize_input_fn authorize_input,
    void *context,
    uint64_t *fee);

/* Apply all transactions in a structurally valid block to a cloned
 * in-memory ledger, then swap state only if every transaction succeeds.
 * This supports ordinary fee-paying transactions only: there is no coinbase,
 * subsidy, PoNP reward, script engine, persistence, or consensus finality.
 */
bool btcF_utxo_ledger_apply_block(
    btcF_utxo_ledger *ledger,
    const btcF_block_v1 *block,
    btcF_utxo_authorize_input_fn authorize_input,
    void *context,
    uint64_t *total_fees);

size_t btcF_utxo_ledger_count(const btcF_utxo_ledger *ledger);

/* Atomic, checksummed snapshot persistence for the in-memory UTXO set.
 * Files are created with owner-only permissions on POSIX platforms.
 */
bool btcF_utxo_ledger_save_snapshot(
    const btcF_utxo_ledger *ledger,
    const char *path);

/* Load and validate a complete snapshot. Returns NULL on any error. */
btcF_utxo_ledger *btcF_utxo_ledger_load_snapshot(const char *path);

#ifdef __cplusplus
}
#endif

#endif
