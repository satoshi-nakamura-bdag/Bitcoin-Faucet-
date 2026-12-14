#ifndef BTCF_TRANSACTION_H
#define BTCF_TRANSACTION_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define BTCF_TX_HASH_SIZE 32u
#define BTCF_TX_MAX_INPUTS 1000u
#define BTCF_TX_MAX_OUTPUTS 1000u
#define BTCF_TX_MAX_SCRIPT_SIZE 10000u
#define BTCF_TX_MAX_SIZE (1024u * 1024u)
typedef struct btcF_tx_input {
    uint8_t previous_txid[BTCF_TX_HASH_SIZE];
    uint32_t previous_output_index;
    const uint8_t *unlocking_data;
    size_t unlocking_data_size;
    uint32_t sequence;
} btcF_tx_input;
typedef struct btcF_tx_output {
    uint64_t amount;
    const uint8_t *locking_data;
    size_t locking_data_size;
} btcF_tx_output;
typedef struct btcF_transaction {
    uint32_t version;
    const btcF_tx_input *inputs;
    size_t input_count;
    const btcF_tx_output *outputs;
    size_t output_count;
    uint32_t lock_time;
} btcF_transaction;
bool btcF_transaction_is_well_formed(const btcF_transaction *transaction);
size_t btcF_transaction_serialized_size(const btcF_transaction *transaction);
bool btcF_transaction_serialize(const btcF_transaction *transaction, uint8_t *output, size_t output_size);
bool btcF_transaction_id(const btcF_transaction *transaction, uint8_t output_txid[BTCF_TX_HASH_SIZE]);
#ifdef __cplusplus
}
#endif
#endif
