#include "btcF_crypto.h"

#include <openssl/evp.h>

bool btcF_ed25519_public_key(
    const uint8_t seed[BTCF_CRYPTO_SEED_SIZE],
    uint8_t public_key[BTCF_CRYPTO_PUBLIC_KEY_SIZE])
{
    EVP_PKEY *key;
    size_t output_size = BTCF_CRYPTO_PUBLIC_KEY_SIZE;
    bool success = false;

    if (seed == NULL || public_key == NULL) {
        return false;
    }

    key = EVP_PKEY_new_raw_private_key(
        EVP_PKEY_ED25519, NULL, seed, BTCF_CRYPTO_SEED_SIZE);
    if (key == NULL) {
        return false;
    }

    if (EVP_PKEY_get_raw_public_key(key, public_key, &output_size) == 1 &&
        output_size == BTCF_CRYPTO_PUBLIC_KEY_SIZE) {
        success = true;
    }

    EVP_PKEY_free(key);
    return success;
}

bool btcF_ed25519_sign(
    const uint8_t seed[BTCF_CRYPTO_SEED_SIZE],
    const uint8_t *message,
    size_t message_size,
    uint8_t signature[BTCF_CRYPTO_SIGNATURE_SIZE])
{
    EVP_PKEY *key;
    EVP_MD_CTX *context;
    size_t signature_size = BTCF_CRYPTO_SIGNATURE_SIZE;
    bool success = false;

    if (seed == NULL || signature == NULL ||
        (message == NULL && message_size != 0u)) {
        return false;
    }

    key = EVP_PKEY_new_raw_private_key(
        EVP_PKEY_ED25519, NULL, seed, BTCF_CRYPTO_SEED_SIZE);
    if (key == NULL) {
        return false;
    }

    context = EVP_MD_CTX_new();
    if (context == NULL) {
        EVP_PKEY_free(key);
        return false;
    }

    if (EVP_DigestSignInit(context, NULL, NULL, NULL, key) == 1 &&
        EVP_DigestSign(context, signature, &signature_size,
                       message, message_size) == 1 &&
        signature_size == BTCF_CRYPTO_SIGNATURE_SIZE) {
        success = true;
    }

    EVP_MD_CTX_free(context);
    EVP_PKEY_free(key);
    return success;
}

bool btcF_ed25519_verify(
    const uint8_t public_key[BTCF_CRYPTO_PUBLIC_KEY_SIZE],
    const uint8_t *message,
    size_t message_size,
    const uint8_t signature[BTCF_CRYPTO_SIGNATURE_SIZE])
{
    EVP_PKEY *key;
    EVP_MD_CTX *context;
    bool success = false;

    if (public_key == NULL || signature == NULL ||
        (message == NULL && message_size != 0u)) {
        return false;
    }

    key = EVP_PKEY_new_raw_public_key(
        EVP_PKEY_ED25519, NULL, public_key, BTCF_CRYPTO_PUBLIC_KEY_SIZE);
    if (key == NULL) {
        return false;
    }

    context = EVP_MD_CTX_new();
    if (context == NULL) {
        EVP_PKEY_free(key);
        return false;
    }

    if (EVP_DigestVerifyInit(context, NULL, NULL, NULL, key) == 1 &&
        EVP_DigestVerify(context, signature, BTCF_CRYPTO_SIGNATURE_SIZE,
                         message, message_size) == 1) {
        success = true;
    }

    EVP_MD_CTX_free(context);
    EVP_PKEY_free(key);
    return success;
}
