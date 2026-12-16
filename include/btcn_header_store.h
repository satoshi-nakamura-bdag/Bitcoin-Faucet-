#ifndef BTCN_HEADER_STORE_H
#define BTCN_HEADER_STORE_H

#include "btcF_block.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define BTCN_HEADER_STORE_FILE_HEADER_SIZE 16u
#define BTCN_HEADER_STORE_MAX_BATCH 2000u

typedef struct btcn_header_store btcn_header_store;

/*
 * Opens or creates an append-only canonical header store.
 * Existing files are fully replayed and every parent/height link is checked.
 * The caller must serialize concurrent access to a store instance.
 */
btcn_header_store *btcn_header_store_open(
    const char *path, const btcF_block_header *expected_genesis);

void btcn_header_store_close(btcn_header_store *store);

/* Appends exactly the direct child of the current tip and fsyncs it. */
bool btcn_header_store_append(
    btcn_header_store *store, const btcF_block_header *header);

/* Atomically appends a bounded contiguous batch or leaves the store unchanged. */
bool btcn_header_store_append_batch(
    btcn_header_store *store, const btcF_block_header *headers, size_t count);

/* Reads a header by zero-based chain height. */
bool btcn_header_store_get(
    const btcn_header_store *store, uint64_t height,
    btcF_block_header *header);

bool btcn_header_store_get_tip(
    const btcn_header_store *store, btcF_block_header *header);

uint64_t btcn_header_store_count(const btcn_header_store *store);

#ifdef __cplusplus
}
#endif

#endif
