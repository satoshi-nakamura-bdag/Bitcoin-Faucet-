#ifndef BTCN_P2P_SYNC_V2_H
#define BTCN_P2P_SYNC_V2_H

#include "btcF_block.h"
#include "btcn_header_store.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define BTCN_P2P_GETHEADERS_V2_SIZE 12u
#define BTCN_P2P_MAX_HEADERS_PER_RESPONSE 2000u

typedef struct btcn_getheaders_v2 {
    uint64_t start_height;
    uint32_t max_headers;
} btcn_getheaders_v2;

/* Canonical fixed-width little-endian getheaders request payload.
 * The request asks for headers beginning at start_height, inclusive.
 */
bool btcn_getheaders_v2_encode(
    const btcn_getheaders_v2 *request,
    uint8_t output[BTCN_P2P_GETHEADERS_V2_SIZE]);

bool btcn_getheaders_v2_decode(
    const uint8_t *payload, size_t payload_size,
    btcn_getheaders_v2 *request);

/* Collects a bounded contiguous response from the persistent header store.
 * The caller must serialize access to the store. An out-of-range start height
 * is a valid empty response; insufficient output capacity is an error.
 */
bool btcn_getheaders_v2_collect(
    const btcn_getheaders_v2 *request,
    const btcn_header_store *store,
    btcF_block_header *headers,
    size_t header_capacity,
    size_t *header_count);

#ifdef __cplusplus
}
#endif
#endif
