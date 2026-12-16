#include "btcn_node_identity_v1.h"
#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <string.h>
bool btcn_node_id_v1_from_ed25519_public_key(const uint8_t public_key[BTCN_NODE_ID_V1_PUBLIC_KEY_SIZE], uint8_t node_id[BTCN_NODE_ID_V1_SIZE])
{
    static const uint8_t domain[] = "BTCN-NODE-ID-V1";
    uint8_t material[sizeof(domain) - 1u + BTCN_NODE_ID_V1_PUBLIC_KEY_SIZE];
    unsigned int digest_size = 0u;
    bool ok;
    if (public_key == NULL || node_id == NULL) return false;
    memcpy(material, domain, sizeof(domain) - 1u);
    memcpy(material + sizeof(domain) - 1u, public_key, BTCN_NODE_ID_V1_PUBLIC_KEY_SIZE);
    ok = EVP_Digest(material, sizeof(material), node_id, &digest_size, EVP_sha256(), NULL) == 1 && digest_size == BTCN_NODE_ID_V1_SIZE;
    OPENSSL_cleanse(material, sizeof(material));
    return ok;
}
bool btcn_node_identity_v1_verify_challenge(const uint8_t public_key[BTCN_NODE_ID_V1_PUBLIC_KEY_SIZE], const uint8_t *challenge, size_t challenge_size, const uint8_t signature[BTCN_NODE_ID_V1_SIGNATURE_SIZE])
{
    EVP_PKEY *key = NULL;
    EVP_MD_CTX *ctx = NULL;
    bool ok = false;
    if (public_key == NULL || challenge == NULL || challenge_size == 0u || signature == NULL) return false;
    key = EVP_PKEY_new_raw_public_key(EVP_PKEY_ED25519, NULL, public_key, BTCN_NODE_ID_V1_PUBLIC_KEY_SIZE);
    ctx = EVP_MD_CTX_new();
    if (key != NULL && ctx != NULL && EVP_DigestVerifyInit(ctx, NULL, NULL, NULL, key) == 1 &&
        EVP_DigestVerify(ctx, signature, BTCN_NODE_ID_V1_SIGNATURE_SIZE, challenge, challenge_size) == 1) ok = true;
    EVP_MD_CTX_free(ctx);
    EVP_PKEY_free(key);
    return ok;
}
