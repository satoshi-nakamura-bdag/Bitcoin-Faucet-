#define _POSIX_C_SOURCE 200809L
#include "btcF_wallet.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

int main(void)
{
    const char passphrase[] = "correct horse battery";
    const char wrong_passphrase[] = "incorrect horse battery";
    const char new_passphrase[] = "new correct horse battery";
    const char known_wif[] =
        "KwDiBf89QgGbjEhKnhXJuH7LrciVrZi3qYjgd9M7rFU73sVHnoWn";
    char path[128], create_path[128], address[BTCF_ADDRESS_BUFFER_SIZE];
    char restored_address[BTCF_ADDRESS_BUFFER_SIZE];
    char exported_wif[BTCF_WIF_BUFFER_SIZE];

    (void)snprintf(path, sizeof(path), "/tmp/btcf-wallet-manager-%ld.dat",
                   (long)getpid());
    (void)unlink(path);
    (void)snprintf(create_path, sizeof(create_path), "/tmp/btcf-wallet-new-%ld.dat", (long)getpid());
    (void)unlink(create_path);

    assert(btcF_wallet_create_file(
        create_path, passphrase, sizeof(passphrase) - 1u, 0x00u,
        address, sizeof(address)));
    assert(btcF_wallet_get_address_file(
        create_path, passphrase, sizeof(passphrase) - 1u, 0x00u,
        restored_address, sizeof(restored_address)));
    assert(strcmp(address, restored_address) == 0);
    assert(unlink(create_path) == 0);

    assert(btcF_wallet_import_wif_file(
        known_wif, 0x80u, path, passphrase, sizeof(passphrase) - 1u,
        0x00u, address, sizeof(address)));
    assert(strcmp(address, "1BgGZ9tcN4rm9KBzDn7KprQz87SZ26SAMH") == 0);

    assert(btcF_wallet_get_address_file(
        path, passphrase, sizeof(passphrase) - 1u, 0x00u,
        restored_address, sizeof(restored_address)));
    assert(strcmp(address, restored_address) == 0);

    assert(btcF_wallet_export_wif_file(
        path, passphrase, sizeof(passphrase) - 1u, 0x80u,
        exported_wif, sizeof(exported_wif)));
    assert(strcmp(exported_wif, known_wif) == 0);

    assert(!btcF_wallet_get_address_file(
        path, wrong_passphrase, sizeof(wrong_passphrase) - 1u, 0x00u,
        restored_address, sizeof(restored_address)));
    assert(restored_address[0] == '\0');

    assert(!btcF_wallet_change_passphrase_file(
        path, wrong_passphrase, sizeof(wrong_passphrase) - 1u,
        new_passphrase, sizeof(new_passphrase) - 1u));
    assert(btcF_wallet_change_passphrase_file(
        path, passphrase, sizeof(passphrase) - 1u,
        new_passphrase, sizeof(new_passphrase) - 1u));
    assert(!btcF_wallet_get_address_file(
        path, passphrase, sizeof(passphrase) - 1u, 0x00u,
        restored_address, sizeof(restored_address)));
    assert(restored_address[0] == '\0');
    assert(btcF_wallet_get_address_file(
        path, new_passphrase, sizeof(new_passphrase) - 1u, 0x00u,
        restored_address, sizeof(restored_address)));
    assert(strcmp(address, restored_address) == 0);

    assert(unlink(path) == 0);
    puts("BTCF wallet manager tests passed.");
    return 0;
}
