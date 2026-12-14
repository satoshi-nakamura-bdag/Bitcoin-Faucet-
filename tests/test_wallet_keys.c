#include "btcF_wallet_keys.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    static const uint8_t one[32] = {
        0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
        0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1
    };
    static const char known_wif[] =
        "KwDiBf89QgGbjEhKnhXJuH7LrciVrZi3qYjgd9M7rFU73sVHnoWn";
    uint8_t imported[32], public_key[33], generated[32];
    char encoded[BTCF_WIF_BUFFER_SIZE];
    uint8_t digest[32], signature[BTCF_SECP256K1_DER_SIGNATURE_MAX_SIZE];
    size_t signature_size = sizeof(signature);
    uint8_t keystore[BTCF_WALLET_KEYSTORE_SIZE], decrypted[32];
    const char passphrase[] = "correct horse battery";
    const char wrong_passphrase[] = "incorrect horse battery";
    memset(digest, 0x5a, sizeof(digest));
    assert(btcF_secp256k1_public_key(one, public_key));
    assert(public_key[0] == 0x02u);
    assert(btcF_secp256k1_sign_digest(one, digest, signature, &signature_size));
    assert(signature_size > 0u && signature_size <= sizeof(signature));
    assert(btcF_secp256k1_verify_digest(public_key, digest, signature, signature_size));
    digest[0] ^= 1u;
    assert(!btcF_secp256k1_verify_digest(public_key, digest, signature, signature_size));
    digest[0] ^= 1u;
    assert(btcF_wif_encode(one, 0x80u, encoded, sizeof(encoded)));
    assert(strcmp(encoded, known_wif) == 0);
    assert(btcF_wif_decode(known_wif, 0x80u, imported));
    assert(memcmp(imported, one, 32u) == 0);
    assert(!btcF_wif_decode(known_wif, 0xefu, imported));
    assert(!btcF_wif_decode("not-a-wif", 0x80u, imported));
    assert(!btcF_wif_encode(one, 0x80u, encoded, 2u));
    assert(!btcF_secp256k1_public_key((const uint8_t[32]){0}, public_key));
    assert(btcF_secp256k1_generate_private_key(generated));
    assert(btcF_secp256k1_public_key(generated, public_key));
    assert(btcF_wif_encode(generated, 0x80u, encoded, sizeof(encoded)));
    assert(btcF_wif_decode(encoded, 0x80u, imported));
    assert(memcmp(imported, generated, 32u) == 0);
    assert(btcF_wallet_keystore_encrypt(generated, passphrase,
                                        sizeof(passphrase) - 1u, keystore));
    assert(btcF_wallet_keystore_decrypt(keystore, passphrase,
                                        sizeof(passphrase) - 1u, decrypted));
    assert(memcmp(decrypted, generated, 32u) == 0);
    assert(!btcF_wallet_keystore_decrypt(keystore, wrong_passphrase,
                                         sizeof(wrong_passphrase) - 1u, decrypted));
    assert(memcmp(decrypted, (uint8_t[32]){0}, 32u) == 0);
    keystore[40] ^= 0x80u;
    assert(!btcF_wallet_keystore_decrypt(keystore, passphrase,
                                         sizeof(passphrase) - 1u, decrypted));
    btcF_wallet_secure_clear(generated, sizeof(generated));
    puts("BTCF secp256k1 and WIF tests passed.");
    return 0;
}
