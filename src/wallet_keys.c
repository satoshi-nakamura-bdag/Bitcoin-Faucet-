#define _POSIX_C_SOURCE 200809L
#define OPENSSL_SUPPRESS_DEPRECATED
#include "btcF_wallet_keys.h"

#include <openssl/bn.h>
#include <openssl/crypto.h>
#include <openssl/ec.h>
#include <openssl/ecdsa.h>
#include <openssl/evp.h>
#include <openssl/obj_mac.h>
#include <openssl/rand.h>

#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>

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
        if (carry != 0u) {
            OPENSSL_cleanse(digits, sizeof(digits));
            return false;
        }
    }
    required = zeros + length + 1u;
    if (output == NULL || output_size < required) {
        OPENSSL_cleanse(digits, sizeof(digits));
        return false;
    }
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
        if (digit < 0) {
            OPENSSL_cleanse(bytes, sizeof(bytes));
            return false;
        }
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
        if (carry != 0u) {
            OPENSSL_cleanse(bytes, sizeof(bytes));
            return false;
        }
    }
    if (zeros + length > output_capacity) {
        OPENSSL_cleanse(bytes, sizeof(bytes));
        return false;
    }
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
    BN_set_flags(scalar, BN_FLG_CONSTTIME);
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

bool btcF_secp256k1_sign_digest(const uint8_t private_key[32],
                                   const uint8_t digest[32],
                                   uint8_t *signature,
                                   size_t *signature_size)
{
    EC_KEY *key = NULL;
    ECDSA_SIG *sig = NULL;
    BIGNUM *scalar = NULL, *order = NULL, *half_order = NULL;
    const BIGNUM *r = NULL, *s = NULL;
    unsigned char *cursor;
    int encoded_size;
    bool ok = false;

    if (private_key == NULL || digest == NULL || signature == NULL ||
        signature_size == NULL || *signature_size < BTCF_SECP256K1_DER_SIGNATURE_MAX_SIZE ||
        !valid_private_scalar(private_key, &scalar)) return false;
    BN_set_flags(scalar, BN_FLG_CONSTTIME);
    key = EC_KEY_new_by_curve_name(NID_secp256k1);
    order = BN_new();
    half_order = BN_new();
    if (key == NULL || order == NULL || half_order == NULL ||
        EC_KEY_set_private_key(key, scalar) != 1 ||
        EC_GROUP_get_order(EC_KEY_get0_group(key), order, NULL) != 1 ||
        BN_rshift1(half_order, order) != 1) goto done;
    sig = ECDSA_do_sign(digest, 32, key);
    if (sig == NULL) goto done;
    ECDSA_SIG_get0(sig, &r, &s);
    if (BN_cmp(s, half_order) > 0) {
        BIGNUM *new_r = BN_dup(r);
        BIGNUM *new_s = BN_new();
        if (new_r == NULL || new_s == NULL ||
            BN_sub(new_s, order, s) != 1 ||
            ECDSA_SIG_set0(sig, new_r, new_s) != 1) {
            BN_free(new_r);
            BN_clear_free(new_s);
            goto done;
        }
    }
    encoded_size = i2d_ECDSA_SIG(sig, NULL);
    if (encoded_size <= 0 || (size_t)encoded_size > *signature_size ||
        (size_t)encoded_size > BTCF_SECP256K1_DER_SIGNATURE_MAX_SIZE) goto done;
    cursor = signature;
    if (i2d_ECDSA_SIG(sig, &cursor) != encoded_size) goto done;
    *signature_size = (size_t)encoded_size;
    ok = true;
done:
    if (!ok) {
        size_t clear_size = *signature_size;
        if (clear_size > BTCF_SECP256K1_DER_SIGNATURE_MAX_SIZE)
            clear_size = BTCF_SECP256K1_DER_SIGNATURE_MAX_SIZE;
        OPENSSL_cleanse(signature, clear_size);
    }
    BN_clear_free(scalar);
    BN_free(order);
    BN_free(half_order);
    ECDSA_SIG_free(sig);
    EC_KEY_free(key);
    return ok;
}

bool btcF_secp256k1_verify_digest(const uint8_t public_key[33],
                                  const uint8_t digest[32],
                                  const uint8_t *signature,
                                  size_t signature_size)
{
    EC_KEY *key = NULL;
    EC_POINT *point = NULL;
    ECDSA_SIG *sig = NULL;
    const unsigned char *cursor;
    const BIGNUM *r = NULL, *s = NULL;
    BIGNUM *order = NULL, *half_order = NULL;
    unsigned char canonical[BTCF_SECP256K1_DER_SIGNATURE_MAX_SIZE];
    unsigned char *out = canonical;
    int canonical_size;
    bool ok = false;

    if (public_key == NULL || digest == NULL || signature == NULL ||
        signature_size == 0u ||
        signature_size > BTCF_SECP256K1_DER_SIGNATURE_MAX_SIZE) return false;
    key = EC_KEY_new_by_curve_name(NID_secp256k1);
    order = BN_new();
    half_order = BN_new();
    if (key == NULL || order == NULL || half_order == NULL) goto done;
    point = EC_POINT_new(EC_KEY_get0_group(key));
    if (point == NULL ||
        EC_POINT_oct2point(EC_KEY_get0_group(key), point, public_key, 33u, NULL) != 1 ||
        EC_POINT_is_on_curve(EC_KEY_get0_group(key), point, NULL) != 1 ||
        EC_KEY_set_public_key(key, point) != 1) goto done;
    cursor = signature;
    sig = d2i_ECDSA_SIG(NULL, &cursor, (long)signature_size);
    if (sig == NULL || cursor != signature + signature_size) goto done;
    canonical_size = i2d_ECDSA_SIG(sig, NULL);
    if (canonical_size <= 0 || (size_t)canonical_size != signature_size ||
        i2d_ECDSA_SIG(sig, &out) != canonical_size ||
        CRYPTO_memcmp(canonical, signature, signature_size) != 0) goto done;
    ECDSA_SIG_get0(sig, &r, &s);
    if (EC_GROUP_get_order(EC_KEY_get0_group(key), order, NULL) != 1 ||
        BN_rshift1(half_order, order) != 1 ||
        BN_is_zero(r) || BN_is_negative(r) || BN_cmp(r, order) >= 0 ||
        BN_is_zero(s) || BN_is_negative(s) || BN_cmp(s, half_order) > 0) goto done;
    ok = ECDSA_do_verify(digest, 32, sig, key) == 1;
done:
    OPENSSL_cleanse(canonical, sizeof(canonical));
    BN_free(order);
    BN_free(half_order);
    ECDSA_SIG_free(sig);
    EC_POINT_free(point);
    EC_KEY_free(key);
    return ok;
}

#define BTCF_KEYSTORE_MAGIC_0 0x42u
#define BTCF_KEYSTORE_MAGIC_1 0x54u
#define BTCF_KEYSTORE_MAGIC_2 0x43u
#define BTCF_KEYSTORE_MAGIC_3 0x57u
#define BTCF_KEYSTORE_VERSION 1u
#define BTCF_KEYSTORE_SALT_OFFSET 5u
#define BTCF_KEYSTORE_NONCE_OFFSET 21u
#define BTCF_KEYSTORE_CIPHER_OFFSET 33u
#define BTCF_KEYSTORE_TAG_OFFSET 65u

static bool hash160(const uint8_t *data, size_t data_size, uint8_t output[20])
{
    uint8_t sha[32];
    unsigned int sha_size = 0u, hash_size = 0u;
    EVP_MD_CTX *ctx = EVP_MD_CTX_new();
    bool ok = false;
    if (ctx != NULL &&
        EVP_DigestInit_ex(ctx, EVP_sha256(), NULL) == 1 &&
        EVP_DigestUpdate(ctx, data, data_size) == 1 &&
        EVP_DigestFinal_ex(ctx, sha, &sha_size) == 1 && sha_size == 32u &&
        EVP_DigestInit_ex(ctx, EVP_ripemd160(), NULL) == 1 &&
        EVP_DigestUpdate(ctx, sha, sha_size) == 1 &&
        EVP_DigestFinal_ex(ctx, output, &hash_size) == 1 && hash_size == 20u)
        ok = true;
    if (!ok) OPENSSL_cleanse(output, 20u);
    OPENSSL_cleanse(sha, sizeof(sha));
    EVP_MD_CTX_free(ctx);
    return ok;
}

bool btcF_address_from_public_key(const uint8_t public_key[33],
                                  uint8_t network_version,
                                  char *address, size_t address_size)
{
    EC_GROUP *group = NULL;
    EC_POINT *point = NULL;
    uint8_t payload[25], checksum[32];
    bool ok = false;
    if (public_key == NULL || address == NULL) return false;
    group = EC_GROUP_new_by_curve_name(NID_secp256k1);
    point = group == NULL ? NULL : EC_POINT_new(group);
    if (point == NULL ||
        EC_POINT_oct2point(group, point, public_key, 33u, NULL) != 1 ||
        EC_POINT_is_on_curve(group, point, NULL) != 1) goto done;
    payload[0] = network_version;
    if (!hash160(public_key, 33u, payload + 1u) ||
        !double_sha256(payload, 21u, checksum)) goto done;
    memcpy(payload + 21u, checksum, 4u);
    ok = base58_encode(payload, sizeof(payload), address, address_size);
done:
    if (!ok && address_size != 0u) address[0] = '\0';
    OPENSSL_cleanse(payload, sizeof(payload));
    OPENSSL_cleanse(checksum, sizeof(checksum));
    EC_POINT_free(point);
    EC_GROUP_free(group);
    return ok;
}

bool btcF_address_decode(const char *address, uint8_t expected_network_version,
                         uint8_t public_key_hash[20])
{
    uint8_t decoded[64], checksum[32];
    size_t decoded_size = 0u;
    bool ok = false;
    if (address == NULL || public_key_hash == NULL) return false;
    if (!base58_decode(address, decoded, sizeof(decoded), &decoded_size) ||
        decoded_size != 25u || decoded[0] != expected_network_version ||
        !double_sha256(decoded, 21u, checksum) ||
        CRYPTO_memcmp(decoded + 21u, checksum, 4u) != 0) goto done;
    memcpy(public_key_hash, decoded + 1u, 20u);
    ok = true;
done:
    if (!ok) OPENSSL_cleanse(public_key_hash, 20u);
    OPENSSL_cleanse(decoded, sizeof(decoded));
    OPENSSL_cleanse(checksum, sizeof(checksum));
    return ok;
}

bool btcF_wallet_keystore_encrypt(const uint8_t private_key[32],
                                  const char *passphrase,
                                  size_t passphrase_size,
                                  uint8_t output[BTCF_WALLET_KEYSTORE_SIZE])
{
    uint8_t derived_key[32];
    BIGNUM *scalar = NULL;
    EVP_CIPHER_CTX *ctx = NULL;
    int written = 0, final_written = 0;
    bool ok = false;

    if (private_key == NULL || passphrase == NULL ||
        passphrase_size < BTCF_WALLET_PASSPHRASE_MIN_SIZE || output == NULL ||
        !valid_private_scalar(private_key, &scalar)) return false;
    BN_clear_free(scalar);
    memset(derived_key, 0, sizeof(derived_key));
    memset(output, 0, BTCF_WALLET_KEYSTORE_SIZE);
    output[0] = BTCF_KEYSTORE_MAGIC_0;
    output[1] = BTCF_KEYSTORE_MAGIC_1;
    output[2] = BTCF_KEYSTORE_MAGIC_2;
    output[3] = BTCF_KEYSTORE_MAGIC_3;
    output[4] = BTCF_KEYSTORE_VERSION;
    if (RAND_bytes(output + BTCF_KEYSTORE_SALT_OFFSET, 16) != 1 ||
        RAND_bytes(output + BTCF_KEYSTORE_NONCE_OFFSET, 12) != 1 ||
        EVP_PBE_scrypt(passphrase, passphrase_size,
                       output + BTCF_KEYSTORE_SALT_OFFSET, 16,
                       UINT64_C(32768), 8u, 1u, UINT64_C(67108864),
                       derived_key, sizeof(derived_key)) != 1) goto done;

    ctx = EVP_CIPHER_CTX_new();
    if (ctx == NULL ||
        EVP_EncryptInit_ex(ctx, EVP_aes_256_gcm(), NULL, NULL, NULL) != 1 ||
        EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_IVLEN, 12, NULL) != 1 ||
        EVP_EncryptInit_ex(ctx, NULL, NULL, derived_key,
                           output + BTCF_KEYSTORE_NONCE_OFFSET) != 1 ||
        EVP_EncryptUpdate(ctx, NULL, &written, output, 33) != 1 ||
        EVP_EncryptUpdate(ctx, output + BTCF_KEYSTORE_CIPHER_OFFSET,
                          &written, private_key, 32) != 1 ||
        written != 32 ||
        EVP_EncryptFinal_ex(ctx, output + BTCF_KEYSTORE_CIPHER_OFFSET + written,
                            &final_written) != 1 ||
        final_written != 0 ||
        EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_GET_TAG, 16,
                            output + BTCF_KEYSTORE_TAG_OFFSET) != 1) goto done;
    ok = true;
done:
    if (!ok) OPENSSL_cleanse(output, BTCF_WALLET_KEYSTORE_SIZE);
    OPENSSL_cleanse(derived_key, sizeof(derived_key));
    EVP_CIPHER_CTX_free(ctx);
    return ok;
}

bool btcF_wallet_keystore_decrypt(
    const uint8_t keystore[BTCF_WALLET_KEYSTORE_SIZE],
    const char *passphrase, size_t passphrase_size, uint8_t private_key[32])
{
    uint8_t derived_key[32];
    EVP_CIPHER_CTX *ctx = NULL;
    BIGNUM *scalar = NULL;
    int written = 0, final_written = 0;
    bool ok = false;

    if (private_key == NULL) return false;
    memset(private_key, 0, 32u);
    memset(derived_key, 0, sizeof(derived_key));
    if (keystore == NULL || passphrase == NULL ||
        passphrase_size < BTCF_WALLET_PASSPHRASE_MIN_SIZE ||
        keystore[0] != BTCF_KEYSTORE_MAGIC_0 ||
        keystore[1] != BTCF_KEYSTORE_MAGIC_1 ||
        keystore[2] != BTCF_KEYSTORE_MAGIC_2 ||
        keystore[3] != BTCF_KEYSTORE_MAGIC_3 ||
        keystore[4] != BTCF_KEYSTORE_VERSION) goto done;
    if (EVP_PBE_scrypt(passphrase, passphrase_size,
                       keystore + BTCF_KEYSTORE_SALT_OFFSET, 16,
                       UINT64_C(32768), 8u, 1u, UINT64_C(67108864),
                       derived_key, sizeof(derived_key)) != 1) goto done;
    ctx = EVP_CIPHER_CTX_new();
    if (ctx == NULL ||
        EVP_DecryptInit_ex(ctx, EVP_aes_256_gcm(), NULL, NULL, NULL) != 1 ||
        EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_IVLEN, 12, NULL) != 1 ||
        EVP_DecryptInit_ex(ctx, NULL, NULL, derived_key,
                           keystore + BTCF_KEYSTORE_NONCE_OFFSET) != 1 ||
        EVP_DecryptUpdate(ctx, NULL, &written, keystore, 33) != 1 ||
        EVP_DecryptUpdate(ctx, private_key, &written,
                          keystore + BTCF_KEYSTORE_CIPHER_OFFSET, 32) != 1 ||
        written != 32 ||
        EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_TAG, 16,
                            (void *)(keystore + BTCF_KEYSTORE_TAG_OFFSET)) != 1 ||
        EVP_DecryptFinal_ex(ctx, private_key + written, &final_written) != 1 ||
        final_written != 0) goto done;
    if (!valid_private_scalar(private_key, &scalar)) goto done;
    BN_clear_free(scalar);
    scalar = NULL;
    ok = true;
done:
    if (!ok) OPENSSL_cleanse(private_key, 32u);
    BN_clear_free(scalar);
    OPENSSL_cleanse(derived_key, sizeof(derived_key));
    EVP_CIPHER_CTX_free(ctx);
    return ok;
}

void btcF_wallet_secure_clear(void *memory, size_t memory_size)
{
    if (memory != NULL && memory_size != 0u)
        OPENSSL_cleanse(memory, memory_size);
}

static bool wallet_write_all(int fd, const uint8_t *data, size_t size)
{
    size_t offset = 0u;
    while (offset < size) {
        ssize_t written = write(fd, data + offset, size - offset);
        if (written < 0 && errno == EINTR) continue;
        if (written <= 0) return false;
        offset += (size_t)written;
    }
    return true;
}

bool btcF_wallet_keystore_save_file(
    const uint8_t private_key[32], const char *passphrase,
    size_t passphrase_size, const char *path)
{
    uint8_t encrypted[BTCF_WALLET_KEYSTORE_SIZE];
    char *temporary_path = NULL;
    size_t path_size;
    int fd = -1;
    bool ok = false;

    if (private_key == NULL || passphrase == NULL ||
        passphrase_size < BTCF_WALLET_PASSPHRASE_MIN_SIZE ||
        path == NULL || path[0] == '\0') return false;
    if (!btcF_wallet_keystore_encrypt(private_key, passphrase,
                                      passphrase_size, encrypted)) goto done;
    path_size = strlen(path);
    if (path_size > SIZE_MAX - 12u) goto done;
    temporary_path = (char *)malloc(path_size + 12u);
    if (temporary_path == NULL) goto done;
    (void)snprintf(temporary_path, path_size + 12u, "%s.tmp.XXXXXX", path);
    fd = mkstemp(temporary_path);
    if (fd < 0) goto done;
    if (fchmod(fd, S_IRUSR | S_IWUSR) != 0 ||
        !wallet_write_all(fd, encrypted, sizeof(encrypted)) || fsync(fd) != 0)
        goto done;
    if (close(fd) != 0) { fd = -1; goto done; }
    fd = -1;
    /* link() creates the destination atomically without replacing an
     * existing wallet file. This prevents accidental key-file clobbering.
     */
    if (link(temporary_path, path) != 0) goto done;
    ok = true;
    (void)unlink(temporary_path);
done:
    if (fd >= 0) (void)close(fd);
    if (!ok && temporary_path != NULL) (void)unlink(temporary_path);
    OPENSSL_cleanse(encrypted, sizeof(encrypted));
    free(temporary_path);
    return ok;
}

bool btcF_wallet_keystore_load_file(
    const char *path, const char *passphrase, size_t passphrase_size,
    uint8_t private_key[32])
{
    uint8_t encrypted[BTCF_WALLET_KEYSTORE_SIZE];
    struct stat info;
    size_t offset = 0u;
    int fd = -1;
    bool ok = false;

    if (private_key == NULL) return false;
    OPENSSL_cleanse(private_key, 32u);
    if (path == NULL || path[0] == '\0' || passphrase == NULL ||
        passphrase_size < BTCF_WALLET_PASSPHRASE_MIN_SIZE) return false;
    fd = open(path, O_RDONLY
#ifdef O_NOFOLLOW
              | O_NOFOLLOW
#endif
    );
    if (fd < 0 || fstat(fd, &info) != 0 || !S_ISREG(info.st_mode) ||
        (info.st_mode & (S_IRWXG | S_IRWXO)) != 0 ||
        info.st_size != (off_t)BTCF_WALLET_KEYSTORE_SIZE) goto done;
    while (offset < sizeof(encrypted)) {
        ssize_t received = read(fd, encrypted + offset, sizeof(encrypted) - offset);
        if (received < 0 && errno == EINTR) continue;
        if (received <= 0) goto done;
        offset += (size_t)received;
    }
    {
        uint8_t extra;
        ssize_t received;
        do { received = read(fd, &extra, 1u); }
        while (received < 0 && errno == EINTR);
        if (received != 0) goto done;
    }
    ok = btcF_wallet_keystore_decrypt(encrypted, passphrase,
                                      passphrase_size, private_key);
done:
    if (fd >= 0) (void)close(fd);
    if (!ok) OPENSSL_cleanse(private_key, 32u);
    OPENSSL_cleanse(encrypted, sizeof(encrypted));
    return ok;
}
