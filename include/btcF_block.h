#ifndef BTCF_BLOCK_H
#define BTCF_BLOCK_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define BTCF_BLOCK_HASH_SIZE 32u
#define BTCF_BLOCK_HEADER_V1_SIZE 116u
#define BTCF_BLOCK_HEADER_V1_VERSION 1u

typedef struct btcF_block_header {
    uint32_t version;
    uint64_t height;
    uint64_t timestamp;
    uint8_t previous_block_hash[BTCF_BLOCK_HASH_SIZE];
    uint8_t transaction_merkle_root[BTCF_BLOCK_HASH_SIZE];
    uint8_t pof_commitment[BTCF_BLOCK_HASH_SIZE];
} btcF_block_header;

/* Validate version and genesis/non-genesis parent invariants. */
bool btcF_block_header_is_valid(const btcF_block_header *header);

/* Serialize the V1 header in canonical little-endian field order. */
bool btcF_block_header_serialize(
    const btcF_block_header *header,
    uint8_t *output,
    size_t output_size);

/* Decode exactly one canonical V1 header; destination is cleared on failure. */
bool btcF_block_header_deserialize(
    const uint8_t *input, size_t input_size, btcF_block_header *header);

/* Verify that candidate is the direct child of parent by height and parent hash. */
bool btcF_block_header_extends(
    const btcF_block_header *parent,
    const btcF_block_header *candidate);

/* Verify the ordered transaction-ID list against the header Merkle commitment.
 * transaction_ids contains transaction_count contiguous 32-byte IDs.
 * Scratch space must be at least transaction_count * 32 bytes.
 */
bool btcF_block_transaction_root_matches(
    const btcF_block_header *header,
    const uint8_t *transaction_ids,
    size_t transaction_count,
    uint8_t *scratch,
    size_t scratch_size);

/* Calculate SHA256(SHA256(serialized_header)). */
bool btcF_block_header_hash(
    const btcF_block_header *header,
    uint8_t output_hash[BTCF_BLOCK_HASH_SIZE]);

#ifdef __cplusplus
}
#endif

#endif
