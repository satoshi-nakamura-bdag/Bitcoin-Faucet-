#define _POSIX_C_SOURCE 200809L
#include "btcF_wallet_keys.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>

int main(void)
{
    static const uint8_t one[32] = {
        0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
        0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1
    };
    static const char known_wif[] =
        "KwDiBf89QgGbjEhKnhXJuH7LrciVrZi3qYjgd9M7rFU73sVHnoWn";
    uint8_t imported[32], public_key[33], generated[32], address_hash[20];
    static const uint8_t generator_public_key[33] = {
        0x02,0x79,0xbe,0x66,0x7e,0xf9,0xdc,0xbb,0xac,0x55,0xa0,
        0x62,0x95,0xce,0x87,0x0b,0x07,0x02,0x9b,0xfc,0xdb,0x2d,
        0xce,0x28,0xd9,0x59,0xf2,0x81,0x5b,0x16,0xf8,0x17,0x98
    };
    char address[BTCF_ADDRESS_BUFFER_SIZE];
    char encoded[BTCF_WIF_BUFFER_SIZE];
    uint8_t digest[32], signature[BTCF_SECP256K1_DER_SIGNATURE_MAX_SIZE];
    size_t signature_size = sizeof(signature);
    uint8_t keystore[BTCF_WALLET_KEYSTORE_SIZE], decrypted[32];
    char wallet_path[128];
    const char passphrase[] = "correct horse battery";
    const char wrong_passphrase[] = "incorrect horse battery";
    memset(digest, 0x5a, sizeof(digest));
    assert(btcF_secp256k1_public_key(one, public_key));
    assert(public_key[0] == 0x02u);
    assert(btcF_address_from_public_key(generator_public_key, 0x00u,
                                        address, sizeof(address)));
    assert(strcmp(address, "1BgGZ9tcN4rm9KBzDn7KprQz87SZ26SAMH") == 0);
    assert(btcF_address_decode(address, 0x00u, address_hash));
    assert(!btcF_address_decode(address, 0x6fu, address_hash));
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
    (void)snprintf(wallet_path, sizeof(wallet_path), "/tmp/btcf-wallet-%ld.dat",
                   (long)getpid());
    (void)unlink(wallet_path);
    assert(btcF_wallet_keystore_save_file(generated, passphrase,
                                          sizeof(passphrase) - 1u, wallet_path));
    assert(!btcF_wallet_keystore_save_file(one, passphrase,
                                           sizeof(passphrase) - 1u, wallet_path));
    {
        struct stat wallet_info;
        assert(stat(wallet_path, &wallet_info) == 0);
        assert((wallet_info.st_mode & (S_IRWXG | S_IRWXO)) == 0);
    }
    assert(btcF_wallet_keystore_load_file(wallet_path, passphrase,
                                          sizeof(passphrase) - 1u, decrypted));
    assert(memcmp(decrypted, generated, 32u) == 0);
    assert(!btcF_wallet_keystore_load_file(wallet_path, wrong_passphrase,
                                           sizeof(wrong_passphrase) - 1u, decrypted));
    assert(memcmp(decrypted, (uint8_t[32]){0}, 32u) == 0);
    assert(unlink(wallet_path) == 0);
    keystore[40] ^= 0x80u;
    assert(!btcF_wallet_keystore_decrypt(keystore, passphrase,
                                         sizeof(passphrase) - 1u, decrypted));
    btcF_wallet_secure_clear(generated, sizeof(generated));
    puts("BTCF secp256k1 and WIF tests passed.");
    return 0;
}
