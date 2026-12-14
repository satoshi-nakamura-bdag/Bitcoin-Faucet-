#include "btcF_utxo.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

int main(void)
{
    btcF_utxo_ledger *ledger, *restored;
    uint8_t txid_a[32], txid_b[32];
    const uint8_t locking_data[] = {0x51u, 0x21u, 0xacu};
    uint64_t amount = 0u;
    char path[128];
    FILE *file;

    (void)snprintf(path, sizeof(path), "/tmp/btcf-utxo-%ld.snapshot",
                   (long)getpid());
    (void)unlink(path);
    memset(txid_a, 0x11, sizeof(txid_a));
    memset(txid_b, 0x22, sizeof(txid_b));

    ledger = btcF_utxo_ledger_create();
    assert(ledger != NULL);
    assert(btcF_utxo_ledger_add_output(ledger, txid_b, 2u, 700u,
                                       locking_data, sizeof(locking_data)));
    assert(btcF_utxo_ledger_add(ledger, txid_a, 1u, 900u));
    assert(btcF_utxo_ledger_save_snapshot(ledger, path));

    restored = btcF_utxo_ledger_load_snapshot(path);
    assert(restored != NULL);
    assert(btcF_utxo_ledger_count(restored) == 2u);
    assert(btcF_utxo_ledger_get(restored, txid_a, 1u, &amount));
    assert(amount == 900u);
    assert(btcF_utxo_ledger_get(restored, txid_b, 2u, &amount));
    assert(amount == 700u);

    file = fopen(path, "r+b");
    assert(file != NULL);
    assert(fseek(file, 20L, SEEK_SET) == 0);
    {
        int byte = fgetc(file);
        assert(byte != EOF);
        assert(fseek(file, 20L, SEEK_SET) == 0);
        assert(fputc(byte ^ 0x01, file) != EOF);
    }
    assert(fclose(file) == 0);
    assert(btcF_utxo_ledger_load_snapshot(path) == NULL);

    btcF_utxo_ledger_destroy(restored);
    btcF_utxo_ledger_destroy(ledger);
    assert(unlink(path) == 0);
    puts("BTCF UTXO snapshot tests passed.");
    return 0;
}
