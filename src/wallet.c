#include "btcF_wallet.h"

#include <openssl/crypto.h>

static bool derive_wallet_address(
    const uint8_t private_key[BTCF_SECP256K1_PRIVATE_KEY_SIZE],
    uint8_t address_version,
    char *address,
    size_t address_size)
{
    uint8_t public_key[BTCF_SECP256K1_COMPRESSED_PUBLIC_KEY_SIZE];
    bool ok = btcF_secp256k1_public_key(private_key, public_key) &&
              btcF_address_from_public_key(public_key, address_version,
                                           address, address_size);
    OPENSSL_cleanse(public_key, sizeof(public_key));
    return ok;
}

bool btcF_wallet_create_file(
    const char *path, const char *passphrase, size_t passphrase_size,
    uint8_t wif_version, uint8_t address_version,
    char *address, size_t address_size)
{
    uint8_t private_key[BTCF_SECP256K1_PRIVATE_KEY_SIZE];
    bool ok = false;
    (void)wif_version; /* Stored WIF version is selected at export time. */
    if (address == NULL || address_size == 0u) return false;
    address[0] = '\0';
    if (!btcF_secp256k1_generate_private_key(private_key)) goto done;
    if (!btcF_wallet_keystore_save_file(private_key, passphrase,
                                        passphrase_size, path)) goto done;
    if (!derive_wallet_address(private_key, address_version,
                               address, address_size)) {
        address[0] = '\0';
        goto done;
    }
    ok = true;
done:
    OPENSSL_cleanse(private_key, sizeof(private_key));
    return ok;
}

bool btcF_wallet_import_wif_file(
    const char *wif, uint8_t expected_wif_version,
    const char *path, const char *passphrase, size_t passphrase_size,
    uint8_t address_version, char *address, size_t address_size)
{
    uint8_t private_key[BTCF_SECP256K1_PRIVATE_KEY_SIZE];
    bool ok = false;
    if (address == NULL || address_size == 0u) return false;
    address[0] = '\0';
    if (!btcF_wif_decode(wif, expected_wif_version, private_key)) goto done;
    if (!btcF_wallet_keystore_save_file(private_key, passphrase,
                                        passphrase_size, path)) goto done;
    if (!derive_wallet_address(private_key, address_version,
                               address, address_size)) {
        address[0] = '\0';
        goto done;
    }
    ok = true;
done:
    OPENSSL_cleanse(private_key, sizeof(private_key));
    return ok;
}

bool btcF_wallet_get_address_file(
    const char *path, const char *passphrase, size_t passphrase_size,
    uint8_t address_version, char *address, size_t address_size)
{
    uint8_t private_key[BTCF_SECP256K1_PRIVATE_KEY_SIZE];
    bool ok = false;
    if (address == NULL || address_size == 0u) return false;
    address[0] = '\0';
    if (!btcF_wallet_keystore_load_file(path, passphrase,
                                        passphrase_size, private_key)) goto done;
    ok = derive_wallet_address(private_key, address_version,
                               address, address_size);
    if (!ok) address[0] = '\0';
done:
    OPENSSL_cleanse(private_key, sizeof(private_key));
    return ok;
}

bool btcF_wallet_export_wif_file(
    const char *path, const char *passphrase, size_t passphrase_size,
    uint8_t wif_version, char *wif, size_t wif_size)
{
    uint8_t private_key[BTCF_SECP256K1_PRIVATE_KEY_SIZE];
    bool ok = false;
    if (wif == NULL || wif_size == 0u) return false;
    wif[0] = '\0';
    if (!btcF_wallet_keystore_load_file(path, passphrase,
                                        passphrase_size, private_key)) goto done;
    ok = btcF_wif_encode(private_key, wif_version, wif, wif_size);
    if (!ok) wif[0] = '\0';
done:
    OPENSSL_cleanse(private_key, sizeof(private_key));
    return ok;
}
