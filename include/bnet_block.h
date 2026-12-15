#ifndef BNET_BLOCK_H
#define BNET_BLOCK_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define BNET_BLOCK_HASH_SIZE 32u
#define BNET_BLOCK_HEADER_V1_SIZE 116u
#define BNET_BLOCK_HEADER_V1_VERSION 1u

typedef struct bnet_block_header {
    uint32_t version;
    uint64_t height;
    uint64_t timestamp;
    uint8_t previous_block_hash[BNET_BLOCK_HASH_SIZE];
    uint8_t transaction_merkle_root[BNET_BLOCK_HASH_SIZE];
    uint8_t ponp_commitment[BNET_BLOCK_HASH_SIZE];
} bnet_block_header;

/* Validate version and genesis/non-genesis parent invariants. */
bool bnet_block_header_is_valid(const bnet_block_header *header);

/* Serialize the V1 header in canonical little-endian field order. */
bool bnet_block_header_serialize(
    const bnet_block_header *header,
    uint8_t *output,
    size_t output_size);

/* Decode exactly one canonical V1 header; destination is cleared on failure. */
bool bnet_block_header_deserialize(
    const uint8_t *input, size_t input_size, bnet_block_header *header);

/* Verify that candidate is the direct child of parent by height and parent hash. */
bool bnet_block_header_extends(
    const bnet_block_header *parent,
    const bnet_block_header *candidate);

/* Verify the ordered transaction-ID list against the header Merkle commitment.
 * transaction_ids contains transaction_count contiguous 32-byte IDs.
 * Scratch space must be at least transaction_count * 32 bytes.
 */
bool bnet_block_transaction_root_matches(
    const bnet_block_header *header,
    const uint8_t *transaction_ids,
    size_t transaction_count,
    uint8_t *scratch,
    size_t scratch_size);

/* Calculate SHA256(SHA256(serialized_header)). */
bool bnet_block_header_hash(
    const bnet_block_header *header,
    uint8_t output_hash[BNET_BLOCK_HASH_SIZE]);

#ifdef __cplusplus
}
#endif

#endif
