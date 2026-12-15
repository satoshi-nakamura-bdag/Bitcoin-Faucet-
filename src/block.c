#include "btcF_block.h"
#include "btcF_merkle.h"

#include <openssl/crypto.h>
#include <openssl/evp.h>

#include <string.h>

static bool btcF_bytes_are_zero(const uint8_t *bytes, size_t length)
{
    size_t index;

    for (index = 0u; index < length; ++index) {
        if (bytes[index] != 0u) {
            return false;
        }
    }
    return true;
}

static void btcF_write_u32_le(uint8_t *output, uint32_t value)
{
    output[0] = (uint8_t)(value & UINT32_C(0xff));
    output[1] = (uint8_t)((value >> 8u) & UINT32_C(0xff));
    output[2] = (uint8_t)((value >> 16u) & UINT32_C(0xff));
    output[3] = (uint8_t)((value >> 24u) & UINT32_C(0xff));
}

static void btcF_write_u64_le(uint8_t *output, uint64_t value)
{
    size_t index;

    for (index = 0u; index < 8u; ++index) {
        output[index] = (uint8_t)(value & UINT64_C(0xff));
        value >>= 8u;
    }
}

bool btcF_block_header_is_valid(const btcF_block_header *header)
{
    if (header == NULL ||
        header->version != BTCF_BLOCK_HEADER_V1_VERSION ||
        header->timestamp == 0u) {
        return false;
    }

    if (header->height == 0u) {
        return btcF_bytes_are_zero(
            header->previous_block_hash, BTCF_BLOCK_HASH_SIZE);
    }

    return !btcF_bytes_are_zero(
        header->previous_block_hash, BTCF_BLOCK_HASH_SIZE);
}

bool btcF_block_header_serialize(
    const btcF_block_header *header,
    uint8_t *output,
    size_t output_size)
{
    size_t offset = 0u;

    if (!btcF_block_header_is_valid(header) ||
        output == NULL ||
        output_size < BTCF_BLOCK_HEADER_V1_SIZE) {
        return false;
    }

    btcF_write_u32_le(output + offset, header->version);
    offset += 4u;
    btcF_write_u64_le(output + offset, header->height);
    offset += 8u;
    btcF_write_u64_le(output + offset, header->timestamp);
    offset += 8u;

    memcpy(output + offset, header->previous_block_hash,
           BTCF_BLOCK_HASH_SIZE);
    offset += BTCF_BLOCK_HASH_SIZE;
    memcpy(output + offset, header->transaction_merkle_root,
           BTCF_BLOCK_HASH_SIZE);
    offset += BTCF_BLOCK_HASH_SIZE;
    memcpy(output + offset, header->pof_commitment,
           BTCF_BLOCK_HASH_SIZE);

    return offset + BTCF_BLOCK_HASH_SIZE == BTCF_BLOCK_HEADER_V1_SIZE;
}

static uint32_t btcF_read_u32_le(const uint8_t *input)
{
    return (uint32_t)input[0] |
        ((uint32_t)input[1] << 8u) |
        ((uint32_t)input[2] << 16u) |
        ((uint32_t)input[3] << 24u);
}

static uint64_t btcF_read_u64_le(const uint8_t *input)
{
    uint64_t value = 0u;
    size_t index;
    for (index = 0u; index < 8u; ++index)
        value |= (uint64_t)input[index] << (8u * index);
    return value;
}

bool btcF_block_header_deserialize(
    const uint8_t *input,
    size_t input_size,
    btcF_block_header *header)
{
    btcF_block_header decoded;
    size_t offset = 0u;
    if (header == NULL) return false;
    memset(header, 0, sizeof(*header));
    if (input == NULL || input_size != BTCF_BLOCK_HEADER_V1_SIZE)
        return false;
    memset(&decoded, 0, sizeof(decoded));
    decoded.version = btcF_read_u32_le(input + offset);
    offset += 4u;
    decoded.height = btcF_read_u64_le(input + offset);
    offset += 8u;
    decoded.timestamp = btcF_read_u64_le(input + offset);
    offset += 8u;
    memcpy(decoded.previous_block_hash, input + offset, BTCF_BLOCK_HASH_SIZE);
    offset += BTCF_BLOCK_HASH_SIZE;
    memcpy(decoded.transaction_merkle_root, input + offset, BTCF_BLOCK_HASH_SIZE);
    offset += BTCF_BLOCK_HASH_SIZE;
    memcpy(decoded.pof_commitment, input + offset, BTCF_BLOCK_HASH_SIZE);
    if (offset + BTCF_BLOCK_HASH_SIZE != input_size ||
        !btcF_block_header_is_valid(&decoded)) {
        OPENSSL_cleanse(&decoded, sizeof(decoded));
        return false;
    }
    memcpy(header, &decoded, sizeof(decoded));
    OPENSSL_cleanse(&decoded, sizeof(decoded));
    return true;
}

bool btcF_block_header_hash(
    const btcF_block_header *header,
    uint8_t output_hash[BTCF_BLOCK_HASH_SIZE])
{
    uint8_t serialized[BTCF_BLOCK_HEADER_V1_SIZE];
    uint8_t first_hash[EVP_MAX_MD_SIZE];
    unsigned int first_hash_length = 0u;
    unsigned int final_hash_length = 0u;
    EVP_MD_CTX *context;
    bool success = false;

    if (output_hash == NULL) {
        return false;
    }
    memset(output_hash, 0, BTCF_BLOCK_HASH_SIZE);
    memset(serialized, 0, sizeof(serialized));
    memset(first_hash, 0, sizeof(first_hash));
    if (!btcF_block_header_serialize(
            header, serialized, sizeof(serialized))) {
        OPENSSL_cleanse(serialized, sizeof(serialized));
        OPENSSL_cleanse(first_hash, sizeof(first_hash));
        return false;
    }

    context = EVP_MD_CTX_new();
    if (context == NULL) {
        OPENSSL_cleanse(serialized, sizeof(serialized));
        OPENSSL_cleanse(first_hash, sizeof(first_hash));
        return false;
    }

    if (EVP_DigestInit_ex(context, EVP_sha256(), NULL) == 1 &&
        EVP_DigestUpdate(context, serialized, sizeof(serialized)) == 1 &&
        EVP_DigestFinal_ex(context, first_hash, &first_hash_length) == 1 &&
        first_hash_length == 32u &&
        EVP_DigestInit_ex(context, EVP_sha256(), NULL) == 1 &&
        EVP_DigestUpdate(context, first_hash, first_hash_length) == 1 &&
        EVP_DigestFinal_ex(context, output_hash, &final_hash_length) == 1 &&
        final_hash_length == BTCF_BLOCK_HASH_SIZE) {
        success = true;
    }

    EVP_MD_CTX_free(context);
    if (!success) {
        OPENSSL_cleanse(output_hash, BTCF_BLOCK_HASH_SIZE);
    }
    OPENSSL_cleanse(serialized, sizeof(serialized));
    OPENSSL_cleanse(first_hash, sizeof(first_hash));
    return success;
}

bool btcF_block_header_extends(
    const btcF_block_header *parent,
    const btcF_block_header *candidate)
{
    uint8_t parent_hash[BTCF_BLOCK_HASH_SIZE];
    bool ok = false;
    if (!btcF_block_header_is_valid(parent) ||
        !btcF_block_header_is_valid(candidate) ||
        parent->height == UINT64_MAX ||
        candidate->height != parent->height + 1u)
        return false;
    if (!btcF_block_header_hash(parent, parent_hash)) return false;
    ok = memcmp(parent_hash, candidate->previous_block_hash,
                sizeof(parent_hash)) == 0;
    OPENSSL_cleanse(parent_hash, sizeof(parent_hash));
    return ok;
}

bool btcF_block_transaction_root_matches(
    const btcF_block_header *header,
    const uint8_t *transaction_ids,
    size_t transaction_count,
    uint8_t *scratch,
    size_t scratch_size)
{
    uint8_t calculated_root[BTCF_BLOCK_HASH_SIZE];
    bool ok;
    if (!btcF_block_header_is_valid(header) ||
        transaction_ids == NULL || scratch == NULL ||
        transaction_count == 0u ||
        transaction_count > SIZE_MAX / BTCF_MERKLE_HASH_SIZE ||
        scratch_size < transaction_count * BTCF_MERKLE_HASH_SIZE)
        return false;
    if (!btcF_merkle_root(transaction_ids, transaction_count, scratch,
                          scratch_size, calculated_root))
        return false;
    ok = CRYPTO_memcmp(calculated_root, header->transaction_merkle_root,
                       sizeof(calculated_root)) == 0;
    OPENSSL_cleanse(calculated_root, sizeof(calculated_root));
    return ok;
}
