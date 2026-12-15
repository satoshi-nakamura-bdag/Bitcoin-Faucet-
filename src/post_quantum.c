#include "btcF_post_quantum.h"

#include <limits.h>
#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <openssl/x509.h>

bool btcF_pq_ml_dsa_65_available(void)
{
    EVP_PKEY_CTX *context =
        EVP_PKEY_CTX_new_from_name(NULL, BTCF_PQ_ALGORITHM_ML_DSA_65, NULL);
    if (context == NULL) return false;
    EVP_PKEY_CTX_free(context);
    return true;
}

bool btcF_pq_ml_dsa_65_generate(
    uint8_t *private_key_der, size_t private_key_capacity,
    size_t *private_key_size,
    uint8_t *public_key_der, size_t public_key_capacity,
    size_t *public_key_size)
{
    EVP_PKEY_CTX *context = NULL;
    EVP_PKEY *key = NULL;
    unsigned char *private_cursor;
    unsigned char *public_cursor;
    int private_length, public_length;
    bool success = false;

    if (private_key_der == NULL || public_key_der == NULL ||
        private_key_size == NULL || public_key_size == NULL ||
        private_key_capacity > (size_t)LONG_MAX ||
        public_key_capacity > (size_t)LONG_MAX) return false;

    *private_key_size = 0u;
    *public_key_size = 0u;
    context = EVP_PKEY_CTX_new_from_name(
        NULL, BTCF_PQ_ALGORITHM_ML_DSA_65, NULL);
    if (context == NULL || EVP_PKEY_keygen_init(context) <= 0 ||
        EVP_PKEY_generate(context, &key) <= 0) goto done;

    private_length = i2d_PrivateKey(key, NULL);
    public_length = i2d_PUBKEY(key, NULL);
    if (private_length <= 0 || public_length <= 0 ||
        (size_t)private_length > private_key_capacity ||
        (size_t)public_length > public_key_capacity) goto done;

    private_cursor = private_key_der;
    public_cursor = public_key_der;
    if (i2d_PrivateKey(key, &private_cursor) != private_length ||
        i2d_PUBKEY(key, &public_cursor) != public_length) goto done;

    *private_key_size = (size_t)private_length;
    *public_key_size = (size_t)public_length;
    success = true;
done:
    EVP_PKEY_free(key);
    EVP_PKEY_CTX_free(context);
    return success;
}

bool btcF_pq_ml_dsa_65_sign(
    const uint8_t *private_key_der, size_t private_key_size,
    const uint8_t *message, size_t message_size,
    uint8_t *signature, size_t signature_capacity,
    size_t *signature_size)
{
    const unsigned char *cursor;
    EVP_PKEY *key = NULL;
    EVP_MD_CTX *context = NULL;
    size_t output_size = signature_capacity;
    bool success = false;

    if (private_key_der == NULL || private_key_size == 0u ||
        private_key_size > (size_t)LONG_MAX ||
        (message == NULL && message_size != 0u) ||
        signature == NULL || signature_size == NULL) return false;

    *signature_size = 0u;
    cursor = private_key_der;
    key = d2i_AutoPrivateKey(NULL, &cursor, (long)private_key_size);
    if (key == NULL || cursor != private_key_der + private_key_size ||
        !EVP_PKEY_is_a(key, BTCF_PQ_ALGORITHM_ML_DSA_65)) goto done;

    context = EVP_MD_CTX_new();
    if (context == NULL ||
        EVP_DigestSignInit_ex(context, NULL, NULL, NULL, NULL, key, NULL) != 1 ||
        EVP_DigestSign(context, signature, &output_size,
                       message, message_size) != 1 ||
        output_size > signature_capacity) goto done;

    *signature_size = output_size;
    success = true;
done:
    EVP_MD_CTX_free(context);
    EVP_PKEY_free(key);
    return success;
}

bool btcF_pq_ml_dsa_65_verify(
    const uint8_t *public_key_der, size_t public_key_size,
    const uint8_t *message, size_t message_size,
    const uint8_t *signature, size_t signature_size)
{
    const unsigned char *cursor;
    EVP_PKEY *key = NULL;
    EVP_MD_CTX *context = NULL;
    bool success = false;

    if (public_key_der == NULL || public_key_size == 0u ||
        public_key_size > (size_t)LONG_MAX ||
        (message == NULL && message_size != 0u) ||
        signature == NULL || signature_size == 0u) return false;

    cursor = public_key_der;
    key = d2i_PUBKEY(NULL, &cursor, (long)public_key_size);
    if (key == NULL || cursor != public_key_der + public_key_size ||
        !EVP_PKEY_is_a(key, BTCF_PQ_ALGORITHM_ML_DSA_65)) goto done;

    context = EVP_MD_CTX_new();
    if (context == NULL ||
        EVP_DigestVerifyInit_ex(context, NULL, NULL, NULL, NULL, key, NULL) != 1 ||
        EVP_DigestVerify(context, signature, signature_size,
                         message, message_size) != 1) goto done;
    success = true;
done:
    EVP_MD_CTX_free(context);
    EVP_PKEY_free(key);
    return success;
}


bool btcF_pq_ml_kem_768_available(void)
{
    EVP_PKEY_CTX *context =
        EVP_PKEY_CTX_new_from_name(NULL, BTCF_PQ_ALGORITHM_ML_KEM_768, NULL);
    if (context == NULL) return false;
    EVP_PKEY_CTX_free(context);
    return true;
}

bool btcF_pq_ml_kem_768_generate(
    uint8_t *private_key_der, size_t private_key_capacity,
    size_t *private_key_size,
    uint8_t *public_key_der, size_t public_key_capacity,
    size_t *public_key_size)
{
    EVP_PKEY_CTX *context = NULL;
    EVP_PKEY *key = NULL;
    unsigned char *private_cursor;
    unsigned char *public_cursor;
    int private_length, public_length;
    bool success = false;

    if (private_key_der == NULL || public_key_der == NULL ||
        private_key_size == NULL || public_key_size == NULL ||
        private_key_capacity > (size_t)LONG_MAX ||
        public_key_capacity > (size_t)LONG_MAX) return false;

    *private_key_size = 0u;
    *public_key_size = 0u;
    context = EVP_PKEY_CTX_new_from_name(
        NULL, BTCF_PQ_ALGORITHM_ML_KEM_768, NULL);
    if (context == NULL || EVP_PKEY_keygen_init(context) <= 0 ||
        EVP_PKEY_generate(context, &key) <= 0) goto done;

    private_length = i2d_PrivateKey(key, NULL);
    public_length = i2d_PUBKEY(key, NULL);
    if (private_length <= 0 || public_length <= 0 ||
        (size_t)private_length > private_key_capacity ||
        (size_t)public_length > public_key_capacity) goto done;

    private_cursor = private_key_der;
    public_cursor = public_key_der;
    if (i2d_PrivateKey(key, &private_cursor) != private_length ||
        i2d_PUBKEY(key, &public_cursor) != public_length) goto done;

    *private_key_size = (size_t)private_length;
    *public_key_size = (size_t)public_length;
    success = true;
done:
    EVP_PKEY_free(key);
    EVP_PKEY_CTX_free(context);
    return success;
}

bool btcF_pq_ml_kem_768_encapsulate(
    const uint8_t *public_key_der, size_t public_key_size,
    uint8_t *ciphertext, size_t ciphertext_capacity,
    size_t *ciphertext_size,
    uint8_t shared_secret[BTCF_PQ_SHARED_SECRET_SIZE])
{
    const unsigned char *cursor;
    EVP_PKEY *key = NULL;
    EVP_PKEY_CTX *context = NULL;
    size_t output_ciphertext_size = ciphertext_capacity;
    size_t output_secret_size = BTCF_PQ_SHARED_SECRET_SIZE;
    bool success = false;

    if (public_key_der == NULL || public_key_size == 0u ||
        public_key_size > (size_t)LONG_MAX || ciphertext == NULL ||
        ciphertext_size == NULL || shared_secret == NULL) return false;
    *ciphertext_size = 0u;
    cursor = public_key_der;
    key = d2i_PUBKEY(NULL, &cursor, (long)public_key_size);
    if (key == NULL || cursor != public_key_der + public_key_size ||
        !EVP_PKEY_is_a(key, BTCF_PQ_ALGORITHM_ML_KEM_768)) goto done;

    context = EVP_PKEY_CTX_new_from_pkey(NULL, key, NULL);
    if (context == NULL || EVP_PKEY_encapsulate_init(context, NULL) <= 0 ||
        EVP_PKEY_encapsulate(context, NULL, &output_ciphertext_size,
                             NULL, &output_secret_size) <= 0 ||
        output_ciphertext_size > ciphertext_capacity ||
        output_secret_size != BTCF_PQ_SHARED_SECRET_SIZE) goto done;

    output_ciphertext_size = ciphertext_capacity;
    output_secret_size = BTCF_PQ_SHARED_SECRET_SIZE;
    if (EVP_PKEY_encapsulate(context, ciphertext, &output_ciphertext_size,
                             shared_secret, &output_secret_size) <= 0 ||
        output_ciphertext_size > ciphertext_capacity ||
        output_secret_size != BTCF_PQ_SHARED_SECRET_SIZE) goto done;

    *ciphertext_size = output_ciphertext_size;
    success = true;
done:
    if (!success) OPENSSL_cleanse(shared_secret, BTCF_PQ_SHARED_SECRET_SIZE);
    EVP_PKEY_CTX_free(context);
    EVP_PKEY_free(key);
    return success;
}

bool btcF_pq_ml_kem_768_decapsulate(
    const uint8_t *private_key_der, size_t private_key_size,
    const uint8_t *ciphertext, size_t ciphertext_size,
    uint8_t shared_secret[BTCF_PQ_SHARED_SECRET_SIZE])
{
    const unsigned char *cursor;
    EVP_PKEY *key = NULL;
    EVP_PKEY_CTX *context = NULL;
    size_t output_secret_size = BTCF_PQ_SHARED_SECRET_SIZE;
    bool success = false;

    if (private_key_der == NULL || private_key_size == 0u ||
        private_key_size > (size_t)LONG_MAX || ciphertext == NULL ||
        ciphertext_size == 0u || shared_secret == NULL) return false;
    cursor = private_key_der;
    key = d2i_AutoPrivateKey(NULL, &cursor, (long)private_key_size);
    if (key == NULL || cursor != private_key_der + private_key_size ||
        !EVP_PKEY_is_a(key, BTCF_PQ_ALGORITHM_ML_KEM_768)) goto done;

    context = EVP_PKEY_CTX_new_from_pkey(NULL, key, NULL);
    if (context == NULL || EVP_PKEY_decapsulate_init(context, NULL) <= 0 ||
        EVP_PKEY_decapsulate(context, shared_secret, &output_secret_size,
                             ciphertext, ciphertext_size) <= 0 ||
        output_secret_size != BTCF_PQ_SHARED_SECRET_SIZE) goto done;
    success = true;
done:
    if (!success) OPENSSL_cleanse(shared_secret, BTCF_PQ_SHARED_SECRET_SIZE);
    EVP_PKEY_CTX_free(context);
    EVP_PKEY_free(key);
    return success;
}
