#include "btcF_post_quantum.h"
#include "btcF_crypto.h"

#include <limits.h>
#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <openssl/x509.h>

#include <string.h>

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


static void btcF_pq_write_u16_le(uint8_t *output, uint16_t value)
{
    output[0] = (uint8_t)(value & 0xffu);
    output[1] = (uint8_t)(value >> 8);
}

static void btcF_pq_write_u32_le(uint8_t *output, uint32_t value)
{
    output[0] = (uint8_t)(value & 0xffu);
    output[1] = (uint8_t)((value >> 8) & 0xffu);
    output[2] = (uint8_t)((value >> 16) & 0xffu);
    output[3] = (uint8_t)(value >> 24);
}

static uint16_t btcF_pq_read_u16_le(const uint8_t *input)
{
    return (uint16_t)((uint16_t)input[0] | ((uint16_t)input[1] << 8));
}

static uint32_t btcF_pq_read_u32_le(const uint8_t *input)
{
    return (uint32_t)input[0] |
           ((uint32_t)input[1] << 8) |
           ((uint32_t)input[2] << 16) |
           ((uint32_t)input[3] << 24);
}

static bool btcF_pq_hybrid_message(
    const uint8_t *message, size_t message_size,
    uint8_t **domain_message, size_t *domain_message_size)
{
    static const uint8_t domain[] = "BTCF-HYBRID-SIGNATURE-V1";
    const size_t domain_size = sizeof(domain) - 1u;
    uint8_t *buffer;

    if ((message == NULL && message_size != 0u) ||
        domain_message == NULL || domain_message_size == NULL ||
        message_size > SIZE_MAX - domain_size) return false;

    buffer = OPENSSL_malloc(domain_size + message_size);
    if (buffer == NULL) return false;
    memcpy(buffer, domain, domain_size);
    if (message_size != 0u) memcpy(buffer + domain_size, message, message_size);
    *domain_message = buffer;
    *domain_message_size = domain_size + message_size;
    return true;
}

bool btcF_hybrid_signature_sign(
    const uint8_t ed25519_seed[BTCF_CRYPTO_SEED_SIZE],
    const uint8_t *ml_dsa_private_der, size_t ml_dsa_private_der_size,
    const uint8_t *message, size_t message_size,
    uint8_t *hybrid_signature, size_t hybrid_signature_capacity,
    size_t *hybrid_signature_size)
{
    static const uint8_t magic[8] = {'B','T','C','F','H','Y','B','1'};
    uint8_t ed_signature[BTCF_CRYPTO_SIGNATURE_SIZE];
    uint8_t *domain_message = NULL;
    size_t domain_message_size = 0u, pq_signature_size = 0u;
    size_t total_size;
    bool success = false;

    if (ed25519_seed == NULL || ml_dsa_private_der == NULL ||
        ml_dsa_private_der_size == 0u || hybrid_signature == NULL ||
        hybrid_signature_size == NULL) return false;
    *hybrid_signature_size = 0u;
    if (!btcF_pq_hybrid_message(message, message_size,
                                &domain_message, &domain_message_size)) return false;

    if (!btcF_ed25519_sign(ed25519_seed, domain_message,
                           domain_message_size, ed_signature)) goto done;
    if (hybrid_signature_capacity < BTCF_PQ_HYBRID_HEADER_SIZE +
                                    BTCF_CRYPTO_SIGNATURE_SIZE) goto done;

    memcpy(hybrid_signature, magic, sizeof(magic));
    btcF_pq_write_u16_le(hybrid_signature + 8u, 1u);
    btcF_pq_write_u16_le(hybrid_signature + 10u, 1u);
    btcF_pq_write_u16_le(hybrid_signature + 12u, 1u);
    btcF_pq_write_u16_le(hybrid_signature + 14u,
                         BTCF_CRYPTO_SIGNATURE_SIZE);
    btcF_pq_write_u32_le(hybrid_signature + 16u, 0u);
    memcpy(hybrid_signature + BTCF_PQ_HYBRID_HEADER_SIZE,
           ed_signature, sizeof(ed_signature));

    if (!btcF_pq_ml_dsa_65_sign(
            ml_dsa_private_der, ml_dsa_private_der_size,
            domain_message, domain_message_size,
            hybrid_signature + BTCF_PQ_HYBRID_HEADER_SIZE +
                BTCF_CRYPTO_SIGNATURE_SIZE,
            hybrid_signature_capacity - BTCF_PQ_HYBRID_HEADER_SIZE -
                BTCF_CRYPTO_SIGNATURE_SIZE,
            &pq_signature_size) ||
        pq_signature_size == 0u || pq_signature_size > UINT32_MAX) goto done;

    btcF_pq_write_u32_le(hybrid_signature + 16u, (uint32_t)pq_signature_size);
    total_size = BTCF_PQ_HYBRID_HEADER_SIZE +
                 BTCF_CRYPTO_SIGNATURE_SIZE + pq_signature_size;
    *hybrid_signature_size = total_size;
    success = true;
done:
    if (!success) OPENSSL_cleanse(hybrid_signature, hybrid_signature_capacity);
    OPENSSL_cleanse(ed_signature, sizeof(ed_signature));
    OPENSSL_clear_free(domain_message, domain_message_size);
    return success;
}

bool btcF_hybrid_signature_verify(
    const uint8_t ed25519_public_key[BTCF_CRYPTO_PUBLIC_KEY_SIZE],
    const uint8_t *ml_dsa_public_der, size_t ml_dsa_public_der_size,
    const uint8_t *message, size_t message_size,
    const uint8_t *hybrid_signature, size_t hybrid_signature_size)
{
    static const uint8_t magic[8] = {'B','T','C','F','H','Y','B','1'};
    const uint8_t *ed_signature, *pq_signature;
    uint32_t pq_signature_size;
    uint8_t *domain_message = NULL;
    size_t domain_message_size = 0u;
    bool success = false;

    if (ed25519_public_key == NULL || ml_dsa_public_der == NULL ||
        ml_dsa_public_der_size == 0u || hybrid_signature == NULL ||
        hybrid_signature_size < BTCF_PQ_HYBRID_HEADER_SIZE +
                                BTCF_CRYPTO_SIGNATURE_SIZE ||
        memcmp(hybrid_signature, magic, sizeof(magic)) != 0 ||
        btcF_pq_read_u16_le(hybrid_signature + 8u) != 1u ||
        btcF_pq_read_u16_le(hybrid_signature + 10u) != 1u ||
        btcF_pq_read_u16_le(hybrid_signature + 12u) != 1u ||
        btcF_pq_read_u16_le(hybrid_signature + 14u) !=
            BTCF_CRYPTO_SIGNATURE_SIZE) return false;

    pq_signature_size = btcF_pq_read_u32_le(hybrid_signature + 16u);
    if (pq_signature_size == 0u ||
        pq_signature_size > BTCF_PQ_SIGNATURE_MAX ||
        hybrid_signature_size != BTCF_PQ_HYBRID_HEADER_SIZE +
            BTCF_CRYPTO_SIGNATURE_SIZE + (size_t)pq_signature_size) return false;

    if (!btcF_pq_hybrid_message(message, message_size,
                                &domain_message, &domain_message_size)) return false;
    ed_signature = hybrid_signature + BTCF_PQ_HYBRID_HEADER_SIZE;
    pq_signature = ed_signature + BTCF_CRYPTO_SIGNATURE_SIZE;

    success = btcF_ed25519_verify(
        ed25519_public_key, domain_message, domain_message_size, ed_signature) &&
        btcF_pq_ml_dsa_65_verify(
            ml_dsa_public_der, ml_dsa_public_der_size,
            domain_message, domain_message_size,
            pq_signature, (size_t)pq_signature_size);
    OPENSSL_clear_free(domain_message, domain_message_size);
    return success;
}
