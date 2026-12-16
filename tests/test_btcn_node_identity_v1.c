#include "btcn_node_identity_v1.h"
#include <assert.h>
#include <openssl/evp.h>
#include <stdint.h>
#include <string.h>
int main(void)
{
    EVP_PKEY_CTX *keygen = EVP_PKEY_CTX_new_id(EVP_PKEY_ED25519, NULL);
    EVP_PKEY *key = NULL;
    EVP_MD_CTX *sign_ctx = NULL;
    uint8_t public_key[BTCN_NODE_ID_V1_PUBLIC_KEY_SIZE];
    uint8_t id_a[BTCN_NODE_ID_V1_SIZE], id_b[BTCN_NODE_ID_V1_SIZE];
    uint8_t signature[BTCN_NODE_ID_V1_SIGNATURE_SIZE];
    const uint8_t challenge[] = "BTCN-HANDSHAKE-CHALLENGE-V1:unique-session-nonce";
    size_t public_key_size = sizeof(public_key), signature_size = sizeof(signature);
    assert(keygen != NULL);
    assert(EVP_PKEY_keygen_init(keygen) == 1);
    assert(EVP_PKEY_keygen(keygen, &key) == 1);
    assert(EVP_PKEY_get_raw_public_key(key, public_key, &public_key_size) == 1);
    assert(public_key_size == sizeof(public_key));
    assert(btcn_node_id_v1_from_ed25519_public_key(public_key, id_a));
    assert(btcn_node_id_v1_from_ed25519_public_key(public_key, id_b));
    assert(memcmp(id_a, id_b, sizeof(id_a)) == 0);
    sign_ctx = EVP_MD_CTX_new();
    assert(sign_ctx != NULL);
    assert(EVP_DigestSignInit(sign_ctx, NULL, NULL, NULL, key) == 1);
    assert(EVP_DigestSign(sign_ctx, signature, &signature_size, challenge, sizeof(challenge) - 1u) == 1);
    assert(signature_size == sizeof(signature));
    assert(btcn_node_identity_v1_verify_challenge(public_key, challenge, sizeof(challenge) - 1u, signature));
    signature[0] ^= 1u;
    assert(!btcn_node_identity_v1_verify_challenge(public_key, challenge, sizeof(challenge) - 1u, signature));
    signature[0] ^= 1u;
    assert(!btcn_node_identity_v1_verify_challenge(public_key, challenge, sizeof(challenge) - 2u, signature));
    EVP_MD_CTX_free(sign_ctx);
    EVP_PKEY_free(key);
    EVP_PKEY_CTX_free(keygen);
    return 0;
}
