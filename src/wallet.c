#define _POSIX_C_SOURCE 200809L
#include "btcF_wallet.h"

#include <openssl/crypto.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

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
    uint8_t address_version,
    char *address, size_t address_size)
{
    uint8_t private_key[BTCF_SECP256K1_PRIVATE_KEY_SIZE];
    bool ok = false;
    if (address == NULL || address_size == 0u) return false;
    address[0] = '\0';
    if (!btcF_secp256k1_generate_private_key(private_key)) goto done;
    if (!derive_wallet_address(private_key, address_version,
                               address, address_size)) goto done;
    if (!btcF_wallet_keystore_save_file(private_key, passphrase,
                                        passphrase_size, path)) {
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
    if (!derive_wallet_address(private_key, address_version,
                               address, address_size)) goto done;
    if (!btcF_wallet_keystore_save_file(private_key, passphrase,
                                        passphrase_size, path)) {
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

bool btcF_wallet_change_passphrase_file(
    const char *path,
    const char *current_passphrase,
    size_t current_passphrase_size,
    const char *new_passphrase,
    size_t new_passphrase_size)
{
    uint8_t private_key[BTCF_SECP256K1_PRIVATE_KEY_SIZE];
    uint8_t keystore[BTCF_WALLET_KEYSTORE_SIZE];
    char *temporary_path = NULL;
    size_t path_size;
    int fd = -1;
    size_t written = 0u;
    bool ok = false;

    if (path == NULL || path[0] == '\0' ||
        new_passphrase == NULL ||
        new_passphrase_size < BTCF_WALLET_PASSPHRASE_MIN_SIZE ||
        !btcF_wallet_keystore_load_file(path, current_passphrase,
                                        current_passphrase_size, private_key))
        goto done;

    if (!btcF_wallet_keystore_encrypt(private_key, new_passphrase,
                                      new_passphrase_size, keystore))
        goto done;

    path_size = strlen(path);
    if (path_size > SIZE_MAX - 12u) goto done;
    temporary_path = (char *)malloc(path_size + 12u);
    if (temporary_path == NULL) goto done;
    (void)snprintf(temporary_path, path_size + 12u, "%s.tmp.XXXXXX", path);
    fd = mkstemp(temporary_path);
    if (fd < 0) goto done;
    if (fchmod(fd, S_IRUSR | S_IWUSR) != 0) goto done;
    while (written < sizeof(keystore)) {
        ssize_t amount = write(fd, keystore + written,
                               sizeof(keystore) - written);
        if (amount < 0 && errno == EINTR) continue;
        if (amount <= 0) goto done;
        written += (size_t)amount;
    }
    if (fsync(fd) != 0) goto done;
    if (close(fd) != 0) { fd = -1; goto done; }
    fd = -1;
    if (rename(temporary_path, path) != 0) goto done;
    ok = true;

done:
    if (fd >= 0) (void)close(fd);
    if (!ok && temporary_path != NULL) (void)unlink(temporary_path);
    if (temporary_path != NULL) free(temporary_path);
    OPENSSL_cleanse(private_key, sizeof(private_key));
    OPENSSL_cleanse(keystore, sizeof(keystore));
    return ok;
}
