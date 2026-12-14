#define OPENSSL_SUPPRESS_DEPRECATED
#include "btcF_wallet_keys.h"

#include <openssl/bn.h>
#include <openssl/crypto.h>
#include <openssl/ec.h>
#include <openssl/evp.h>
#include <openssl/obj_mac.h>
#include <openssl/rand.h>

#include <string.h>

static const char BASE58_ALPHABET[] =
    "123456789ABCDEFGHJKLMNPQRSTUVWXYZabcdefghijkmnopqrstuvwxyz";

static bool valid_private_scalar(const uint8_t key[32], BIGNUM **number)
{
    EC_GROUP *group = NULL;
    BIGNUM *order = NULL;
    BIGNUM *value = NULL;
    bool valid = false;

    if (key == NULL || number == NULL) return false;
    *number = NULL;
    group = EC_GROUP_new_by_curve_name(NID_secp256k1);
    order = BN_new();
    value = BN_bin2bn(key, 32, NULL);
    if (group != NULL && order != NULL && value != NULL &&
        EC_GROUP_get_order(group, order, NULL) == 1 &&
        !BN_is_zero(value) && !BN_is_negative(value) &&
        BN_cmp(value, order) < 0) {
        *number = value;
        value = NULL;
        valid = true;
    }
    BN_clear_free(value);
    BN_free(order);
    EC_GROUP_free(group);
    return valid;
}

static bool double_sha256(const uint8_t *data, size_t size, uint8_t digest[32])
{
    uint8_t first[EVP_MAX_MD_SIZE];
    unsigned int first_size = 0u, second_size = 0u;
    EVP_MD_CTX *ctx = EVP_MD_CTX_new();
    bool ok = false;

    if (ctx != NULL &&
        EVP_DigestInit_ex(ctx, EVP_sha256(), NULL) == 1 &&
        EVP_DigestUpdate(ctx, data, size) == 1 &&
        EVP_DigestFinal_ex(ctx, first, &first_size) == 1 &&
        first_size == 32u &&
        EVP_DigestInit_ex(ctx, EVP_sha256(), NULL) == 1 &&
        EVP_DigestUpdate(ctx, first, first_size) == 1 &&
        EVP_DigestFinal_ex(ctx, digest, &second_size) == 1 &&
        second_size == 32u) ok = true;

    OPENSSL_cleanse(first, sizeof(first));
    EVP_MD_CTX_free(ctx);
    return ok;
}

static bool base58_encode(const uint8_t *input, size_t input_size,
                          char *output, size_t output_size)
{
    uint8_t digits[64];
    size_t zeros = 0u, length = 0u, i, j, required;
    memset(digits, 0, sizeof(digits));
    while (zeros < input_size && input[zeros] == 0u) ++zeros;

    for (i = zeros; i < input_size; ++i) {
        unsigned int carry = input[i];
        for (j = 0u; j < length; ++j) {
            carry += (unsigned int)digits[j] << 8u;
            digits[j] = (uint8_t)(carry % 58u);
            carry /= 58u;
        }
        while (carry != 0u && length < sizeof(digits)) {
            digits[length++] = (uint8_t)(carry % 58u);
            carry /= 58u;
        }
        if (carry != 0u) return false;
    }
    required = zeros + length + 1u;
    if (output == NULL || output_size < required) return false;
    for (i = 0u; i < zeros; ++i) output[i] = '1';
    for (i = 0u; i < length; ++i)
        output[zeros + i] = BASE58_ALPHABET[digits[length - 1u - i]];
    output[zeros + length] = '\0';
    OPENSSL_cleanse(digits, sizeof(digits));
    return true;
}

static int base58_value(char c)
{
    const char *p = strchr(BASE58_ALPHABET, c);
    return p == NULL ? -1 : (int)(p - BASE58_ALPHABET);
}

static bool base58_decode(const char *input, uint8_t *output,
                          size_t output_capacity, size_t *output_size)
{
    uint8_t bytes[64];
    size_t zeros = 0u, length = 0u, i, j, n;
    if (input == NULL || output == NULL || output_size == NULL) return false;
    n = strlen(input);
    if (n == 0u || n > BTCF_WIF_MAX_LENGTH) return false;
    memset(bytes, 0, sizeof(bytes));
    while (zeros < n && input[zeros] == '1') ++zeros;

    for (i = zeros; i < n; ++i) {
        int digit = base58_value(input[i]);
        unsigned int carry;
        if (digit < 0) return false;
        carry = (unsigned int)digit;
        for (j = 0u; j < length; ++j) {
            carry += (unsigned int)bytes[j] * 58u;
            bytes[j] = (uint8_t)(carry & 0xffu);
            carry >>= 8u;
        }
        while (carry != 0u && length < sizeof(bytes)) {
            bytes[length++] = (uint8_t)(carry & 0xffu);
            carry >>= 8u;
        }
        if (carry != 0u) return false;
    }
    if (zeros + length > output_capacity) return false;
    memset(output, 0, zeros);
    for (i = 0u; i < length; ++i)
        output[zeros + i] = bytes[length - 1u - i];
    *output_size = zeros + length;
    OPENSSL_cleanse(bytes, sizeof(bytes));
    return true;
}

bool btcF_secp256k1_generate_private_key(uint8_t private_key[32])
{
    BIGNUM *value = NULL;
    bool ok = false;
    unsigned int attempt;
    if (private_key == NULL) return false;
    for (attempt = 0u; attempt < 128u; ++attempt) {
        if (RAND_bytes(private_key, 32) != 1) break;
        if (valid_private_scalar(private_key, &value)) {
            ok = true;
            BN_clear_free(value);
            break;
        }
    }
    if (!ok) OPENSSL_cleanse(private_key, 32);
    return ok;
}

bool btcF_secp256k1_public_key(const uint8_t private_key[32], uint8_t public_key[33])
{
    EC_GROUP *group = NULL;
    EC_POINT *point = NULL;
    BIGNUM *scalar = NULL;
    size_t written;
    bool ok = false;
    if (private_key == NULL || public_key == NULL ||
        !valid_private_scalar(private_key, &scalar)) return false;
    group = EC_GROUP_new_by_curve_name(NID_secp256k1);
    point = group == NULL ? NULL : EC_POINT_new(group);
    if (point != NULL &&
        EC_POINT_mul(group, point, scalar, NULL, NULL, NULL) == 1) {
        written = EC_POINT_point2oct(group, point, POINT_CONVERSION_COMPRESSED,
                                     public_key, 33u, NULL);
        ok = written == 33u;
    }
    if (!ok) OPENSSL_cleanse(public_key, 33u);
    BN_clear_free(scalar);
    EC_POINT_free(point);
    EC_GROUP_free(group);
    return ok;
}

bool btcF_wif_encode(const uint8_t private_key[32], uint8_t version,
                    char *output, size_t output_size)
{
    uint8_t payload[38], checksum[32];
    BIGNUM *scalar = NULL;
    bool ok = false;
    if (private_key == NULL || output == NULL ||
        !valid_private_scalar(private_key, &scalar)) return false;
    BN_clear_free(scalar);
    payload[0] = version;
    memcpy(payload + 1u, private_key, 32u);
    payload[33] = 0x01u;
    if (double_sha256(payload, 34u, checksum)) {
        memcpy(payload + 34u, checksum, 4u);
        ok = base58_encode(payload, sizeof(payload), output, output_size);
    }
    if (!ok && output_size != 0u) output[0] = '\0';
    OPENSSL_cleanse(payload, sizeof(payload));
    OPENSSL_cleanse(checksum, sizeof(checksum));
    return ok;
}

bool btcF_wif_decode(const char *wif, uint8_t expected_version, uint8_t private_key[32])
{
    uint8_t decoded[64], checksum[32];
    size_t decoded_size = 0u;
    BIGNUM *scalar = NULL;
    bool ok = false;
    if (wif == NULL || private_key == NULL) return false;
    if (!base58_decode(wif, decoded, sizeof(decoded), &decoded_size) ||
        decoded_size != 38u || decoded[0] != expected_version ||
        decoded[33] != 0x01u ||
        !double_sha256(decoded, 34u, checksum) ||
        CRYPTO_memcmp(decoded + 34u, checksum, 4u) != 0) goto done;
    if (!valid_private_scalar(decoded + 1u, &scalar)) goto done;
    BN_clear_free(scalar);
    scalar = NULL;
    memcpy(private_key, decoded + 1u, 32u);
    ok = true;
done:
    if (!ok) OPENSSL_cleanse(private_key, 32u);
    BN_clear_free(scalar);
    OPENSSL_cleanse(decoded, sizeof(decoded));
    OPENSSL_cleanse(checksum, sizeof(checksum));
    return ok;
}

void btcF_wallet_secure_clear(void *memory, size_t memory_size)
{
    if (memory != NULL && memory_size != 0u)
        OPENSSL_cleanse(memory, memory_size);
}
