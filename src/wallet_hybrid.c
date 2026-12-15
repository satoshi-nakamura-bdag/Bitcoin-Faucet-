#include "btcF_wallet_hybrid.h"

#include "btcF_post_quantum.h"
#include "btcF_wallet_keys.h"

#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <string.h>

static const uint8_t wallet_hybrid_magic[8] =
    {'B','T','C','F','W','H','S','1'};
static const uint8_t wallet_hybrid_domain[] =
    "BTCF-WALLET-HYBRID-SPEND-V1";

static void write_u16(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)(v & 0xffu);
    p[1] = (uint8_t)(v >> 8);
}

static void write_u32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
}

static uint16_t read_u16(const uint8_t *p)
{
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

static uint32_t read_u32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static bool build_domain_message(const uint8_t *message, size_t message_size,
                                 uint8_t **output, size_t *output_size)
{
    const size_t domain_size = sizeof(wallet_hybrid_domain) - 1u;
    uint8_t *buffer;
    if ((message == NULL && message_size != 0u) || output == NULL ||
        output_size == NULL || message_size > SIZE_MAX - domain_size)
        return false;
    buffer = OPENSSL_malloc(domain_size + message_size);
    if (buffer == NULL) return false;
    memcpy(buffer, wallet_hybrid_domain, domain_size);
    if (message_size != 0u)
        memcpy(buffer + domain_size, message, message_size);
    *output = buffer;
    *output_size = domain_size + message_size;
    return true;
}

static bool sha256_message(const uint8_t *message, size_t message_size,
                           uint8_t digest[32])
{
    EVP_MD_CTX *ctx = EVP_MD_CTX_new();
    unsigned int written = 0u;
    bool ok = ctx != NULL &&
        EVP_DigestInit_ex(ctx, EVP_sha256(), NULL) == 1 &&
        EVP_DigestUpdate(ctx, message, message_size) == 1 &&
        EVP_DigestFinal_ex(ctx, digest, &written) == 1 && written == 32u;
    EVP_MD_CTX_free(ctx);
    if (!ok) OPENSSL_cleanse(digest, 32u);
    return ok;
}

bool btcF_wallet_hybrid_sign(
    const uint8_t secp256k1_private_key[32],
    const uint8_t *ml_dsa_private_der, size_t ml_dsa_private_der_size,
    const uint8_t *message, size_t message_size,
    uint8_t *envelope, size_t envelope_capacity, size_t *envelope_size)
{
    uint8_t *domain_message = NULL;
    uint8_t digest[32] = {0};
    uint8_t classical_signature[BTCF_SECP256K1_DER_SIGNATURE_MAX_SIZE];
    uint8_t pq_signature[BTCF_PQ_SIGNATURE_MAX];
    size_t domain_size = 0u, classical_size = sizeof(classical_signature);
    size_t pq_size = 0u, total;
    bool ok = false;

    if (envelope_size == NULL) return false;
    *envelope_size = 0u;
    if (secp256k1_private_key == NULL || ml_dsa_private_der == NULL ||
        ml_dsa_private_der_size == 0u || envelope == NULL ||
        !build_domain_message(message, message_size,
                              &domain_message, &domain_size)) return false;

    if (!sha256_message(domain_message, domain_size, digest) ||
        !btcF_secp256k1_sign_digest(secp256k1_private_key, digest,
                                    classical_signature, &classical_size) ||
        !btcF_pq_ml_dsa_65_sign(
            ml_dsa_private_der, ml_dsa_private_der_size,
            domain_message, domain_size, pq_signature, sizeof(pq_signature),
            &pq_size) ||
        classical_size == 0u || classical_size > UINT16_MAX ||
        pq_size == 0u || pq_size > UINT32_MAX) goto done;

    total = BTCF_WALLET_HYBRID_HEADER_SIZE + classical_size + pq_size;
    if (total > envelope_capacity) goto done;
    memcpy(envelope, wallet_hybrid_magic, sizeof(wallet_hybrid_magic));
    write_u16(envelope + 8u, 1u);
    write_u16(envelope + 10u, 1u);
    write_u16(envelope + 12u, 1u);
    write_u16(envelope + 14u, (uint16_t)classical_size);
    write_u32(envelope + 16u, (uint32_t)pq_size);
    memcpy(envelope + BTCF_WALLET_HYBRID_HEADER_SIZE,
           classical_signature, classical_size);
    memcpy(envelope + BTCF_WALLET_HYBRID_HEADER_SIZE + classical_size,
           pq_signature, pq_size);
    *envelope_size = total;
    ok = true;

done:
    if (!ok && envelope != NULL && envelope_capacity != 0u)
        OPENSSL_cleanse(envelope, envelope_capacity);
    OPENSSL_cleanse(digest, sizeof(digest));
    OPENSSL_cleanse(classical_signature, sizeof(classical_signature));
    OPENSSL_cleanse(pq_signature, sizeof(pq_signature));
    OPENSSL_clear_free(domain_message, domain_size);
    return ok;
}

bool btcF_wallet_hybrid_verify(
    const uint8_t secp256k1_public_key[33],
    const uint8_t *ml_dsa_public_der, size_t ml_dsa_public_der_size,
    const uint8_t *message, size_t message_size,
    const uint8_t *envelope, size_t envelope_size)
{
    uint8_t *domain_message = NULL;
    uint8_t digest[32] = {0};
    size_t domain_size = 0u;
    uint16_t classical_size;
    uint32_t pq_size;
    const uint8_t *classical_signature;
    const uint8_t *pq_signature;
    bool ok = false;

    if (secp256k1_public_key == NULL || ml_dsa_public_der == NULL ||
        ml_dsa_public_der_size == 0u || envelope == NULL ||
        envelope_size < BTCF_WALLET_HYBRID_HEADER_SIZE ||
        memcmp(envelope, wallet_hybrid_magic, sizeof(wallet_hybrid_magic)) != 0 ||
        read_u16(envelope + 8u) != 1u ||
        read_u16(envelope + 10u) != 1u ||
        read_u16(envelope + 12u) != 1u) return false;

    classical_size = read_u16(envelope + 14u);
    pq_size = read_u32(envelope + 16u);
    if (classical_size == 0u ||
        classical_size > BTCF_SECP256K1_DER_SIGNATURE_MAX_SIZE ||
        pq_size == 0u || pq_size > BTCF_PQ_SIGNATURE_MAX ||
        envelope_size != BTCF_WALLET_HYBRID_HEADER_SIZE +
                         (size_t)classical_size + (size_t)pq_size)
        return false;

    if (!build_domain_message(message, message_size,
                              &domain_message, &domain_size) ||
        !sha256_message(domain_message, domain_size, digest)) goto done;

    classical_signature = envelope + BTCF_WALLET_HYBRID_HEADER_SIZE;
    pq_signature = classical_signature + classical_size;
    ok = btcF_secp256k1_verify_digest(
             secp256k1_public_key, digest,
             classical_signature, classical_size) &&
         btcF_pq_ml_dsa_65_verify(
             ml_dsa_public_der, ml_dsa_public_der_size,
             domain_message, domain_size, pq_signature, pq_size);

done:
    OPENSSL_cleanse(digest, sizeof(digest));
    OPENSSL_clear_free(domain_message, domain_size);
    return ok;
}
