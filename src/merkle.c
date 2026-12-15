#include "btcF_merkle.h"

#include <openssl/evp.h>

#include <string.h>

static const uint8_t BTCF_MERKLE_LEAF_DOMAIN[] = "BTCF-MERKLE-LEAF-V1";
static const uint8_t BTCF_MERKLE_NODE_DOMAIN[] = "BTCF-MERKLE-NODE-V1";

static bool btcF_sha256_parts(
    const uint8_t *first,
    size_t first_size,
    const uint8_t *second,
    size_t second_size,
    const uint8_t *third,
    size_t third_size,
    uint8_t output[BTCF_MERKLE_HASH_SIZE])
{
    EVP_MD_CTX *context;
    unsigned int output_size = 0u;
    bool success = false;

    context = EVP_MD_CTX_new();
    if (context == NULL) {
        return false;
    }

    if (EVP_DigestInit_ex(context, EVP_sha256(), NULL) == 1 &&
        (first_size == 0u ||
         EVP_DigestUpdate(context, first, first_size) == 1) &&
        (second_size == 0u ||
         EVP_DigestUpdate(context, second, second_size) == 1) &&
        (third_size == 0u ||
         EVP_DigestUpdate(context, third, third_size) == 1) &&
        EVP_DigestFinal_ex(context, output, &output_size) == 1 &&
        output_size == BTCF_MERKLE_HASH_SIZE) {
        success = true;
    }

    EVP_MD_CTX_free(context);
    return success;
}

bool btcF_merkle_root(
    const uint8_t *transaction_ids,
    size_t transaction_count,
    uint8_t *scratch,
    size_t scratch_size,
    uint8_t output_root[BTCF_MERKLE_HASH_SIZE])
{
    size_t required_size;
    size_t index;
    size_t active_count;

    if (output_root == NULL) {
        return false;
    }
    memset(output_root, 0, BTCF_MERKLE_HASH_SIZE);
    if (transaction_ids == NULL || scratch == NULL ||
        transaction_count == 0u ||
        transaction_count > SIZE_MAX / BTCF_MERKLE_HASH_SIZE) {
        return false;
    }

    required_size = transaction_count * BTCF_MERKLE_HASH_SIZE;
    if (scratch_size < required_size) {
        return false;
    }

    for (index = 0u; index < transaction_count; ++index) {
        const uint8_t *transaction_id =
            transaction_ids + (index * BTCF_MERKLE_HASH_SIZE);

        if (!btcF_sha256_parts(
                BTCF_MERKLE_LEAF_DOMAIN,
                sizeof(BTCF_MERKLE_LEAF_DOMAIN) - 1u,
                transaction_id,
                BTCF_MERKLE_HASH_SIZE,
                NULL,
                0u,
                scratch + (index * BTCF_MERKLE_HASH_SIZE))) {
            memset(output_root, 0, BTCF_MERKLE_HASH_SIZE);
            return false;
        }
    }

    active_count = transaction_count;
    while (active_count > 1u) {
        size_t parent_count = (active_count + 1u) / 2u;

        for (index = 0u; index < parent_count; ++index) {
            size_t left_index = index * 2u;
            size_t right_index = left_index + 1u;
            const uint8_t *left =
                scratch + (left_index * BTCF_MERKLE_HASH_SIZE);
            const uint8_t *right;

            if (right_index >= active_count) {
                right = left;
            } else {
                right = scratch + (right_index * BTCF_MERKLE_HASH_SIZE);
            }

            if (!btcF_sha256_parts(
                    BTCF_MERKLE_NODE_DOMAIN,
                    sizeof(BTCF_MERKLE_NODE_DOMAIN) - 1u,
                    left,
                    BTCF_MERKLE_HASH_SIZE,
                    right,
                    BTCF_MERKLE_HASH_SIZE,
                    scratch + (index * BTCF_MERKLE_HASH_SIZE))) {
                memset(output_root, 0, BTCF_MERKLE_HASH_SIZE);
                return false;
            }
        }

        active_count = parent_count;
    }

    memcpy(output_root, scratch, BTCF_MERKLE_HASH_SIZE);
    return true;
}
