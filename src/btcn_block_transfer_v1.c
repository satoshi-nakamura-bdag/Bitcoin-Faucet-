#include "btcn_block_transfer_v1.h"

#include <openssl/crypto.h>
#include <string.h>

static bool nonzero_hash(const uint8_t hash[32])
{
    uint8_t value = 0u;
    size_t i;
    for (i = 0u; i < 32u; ++i) value |= hash[i];
    return value != 0u;
}

bool btcn_getblock_v1_encode(const uint8_t block_hash[32], uint8_t output[32])
{
    if (block_hash == NULL || output == NULL || !nonzero_hash(block_hash))
        return false;
    memcpy(output, block_hash, 32u);
    return true;
}

bool btcn_getblock_v1_decode(const uint8_t *payload, size_t payload_size,
                             uint8_t block_hash[32])
{
    if (block_hash != NULL) memset(block_hash, 0, 32u);
    if (payload == NULL || payload_size != 32u || block_hash == NULL ||
        !nonzero_hash(payload)) return false;
    memcpy(block_hash, payload, 32u);
    return true;
}

bool btcn_block_response_v1_decode(
    const uint8_t *payload, size_t payload_size,
    const uint8_t requested_hash[32],
    btcF_transaction *transactions, size_t transaction_capacity,
    btcF_tx_input *inputs, size_t input_capacity,
    btcF_tx_output *outputs, size_t output_capacity,
    uint8_t *script_storage, size_t script_storage_size,
    btcF_block_v1 *block)
{
    btcF_block_v1 decoded;
    uint8_t actual_hash[32];
    bool ok = false;

    if (block == NULL) return false;
    memset(block, 0, sizeof(*block));
    memset(&decoded, 0, sizeof(decoded));
    memset(actual_hash, 0, sizeof(actual_hash));
    if (payload == NULL || requested_hash == NULL ||
        !nonzero_hash(requested_hash) ||
        !btcF_block_v1_deserialize(
            payload, payload_size, transactions, transaction_capacity,
            inputs, input_capacity, outputs, output_capacity,
            script_storage, script_storage_size, &decoded) ||
        !btcF_block_header_hash(&decoded.header, actual_hash) ||
        CRYPTO_memcmp(actual_hash, requested_hash, 32u) != 0)
        goto done;

    *block = decoded;
    ok = true;
done:
    OPENSSL_cleanse(actual_hash, sizeof(actual_hash));
    if (!ok && transactions != NULL && transaction_capacity != 0u)
        memset(transactions, 0, transaction_capacity * sizeof(*transactions));
    return ok;
}
