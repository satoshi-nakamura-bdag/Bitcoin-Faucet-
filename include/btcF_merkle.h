#ifndef BTCF_MERKLE_H
#define BTCF_MERKLE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define BTCF_MERKLE_HASH_SIZE 32u

/*
 * Calculate a domain-separated Merkle root from contiguous 32-byte txids.
 * The caller supplies scratch space of at least transaction_count * 32 bytes.
 * Empty trees are rejected. Odd levels duplicate the final hash.
 */
bool btcF_merkle_root(
    const uint8_t *transaction_ids,
    size_t transaction_count,
    uint8_t *scratch,
    size_t scratch_size,
    uint8_t output_root[BTCF_MERKLE_HASH_SIZE]);

#ifdef __cplusplus
}
#endif

#endif
