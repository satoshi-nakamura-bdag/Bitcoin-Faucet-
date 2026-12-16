#ifndef BTCN_BLOCK_STORE_V1_H
#define BTCN_BLOCK_STORE_V1_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "btcF_block_v1.h"

#ifdef __cplusplus
extern "C" {
#endif

#define BTCN_BLOCK_STORE_V1_MAX_BLOCK_SIZE BTCF_BLOCK_V1_MAX_SIZE

typedef struct btcn_block_store_v1 btcn_block_store_v1;

/* Opens an append-only block store anchored to the configured genesis header.
 * Existing records are replayed and checked for framing, checksum, header hash,
 * and contiguous parent linkage. */
btcn_block_store_v1 *btcn_block_store_v1_open(
    const char *path, const btcF_block_header *genesis);
void btcn_block_store_v1_close(btcn_block_store_v1 *store);

/* Append a previously decoded and fully validated canonical block envelope.
 * The store independently checks its header hash and chain linkage. */
bool btcn_block_store_v1_append(
    btcn_block_store_v1 *store, const uint8_t *block_data,
    size_t block_size, uint8_t block_hash[32]);

/* Read a block by canonical header hash. */
bool btcn_block_store_v1_read(
    const btcn_block_store_v1 *store, const uint8_t block_hash[32],
    uint8_t *output, size_t output_capacity, size_t *written_size);

uint64_t btcn_block_store_v1_count(const btcn_block_store_v1 *store);
bool btcn_block_store_v1_get_tip(
    const btcn_block_store_v1 *store, btcF_block_header *header);

#ifdef __cplusplus
}
#endif
#endif
