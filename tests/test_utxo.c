#include "btcF_utxo.h"
#include "btcF_supply.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    uint8_t first[BTCF_UTXO_HASH_SIZE];
    uint8_t second[BTCF_UTXO_HASH_SIZE];
    uint64_t amount = 0u;
    btcF_utxo_ledger *ledger = btcF_utxo_ledger_create();

    assert(ledger != NULL);
    memset(first, 0x11, sizeof(first));
    memset(second, 0x22, sizeof(second));

    assert(btcF_utxo_ledger_count(ledger) == 0u);
    assert(btcF_utxo_ledger_add(ledger, first, 0u, UINT64_C(125000000)));
    assert(btcF_utxo_ledger_add(ledger, first, 1u, UINT64_C(250000000)));
    assert(btcF_utxo_ledger_add(ledger, second, 0u, UINT64_C(500000000)));
    assert(btcF_utxo_ledger_count(ledger) == 3u);

    assert(!btcF_utxo_ledger_add(ledger, first, 0u, UINT64_C(1)));
    assert(btcF_utxo_ledger_get(ledger, first, 1u, &amount));
    assert(amount == UINT64_C(250000000));
    assert(!btcF_utxo_ledger_get(ledger, second, 9u, &amount));

    assert(btcF_utxo_ledger_spend(ledger, first, 0u));
    assert(!btcF_utxo_ledger_spend(ledger, first, 0u));
    assert(!btcF_utxo_ledger_get(ledger, first, 0u, &amount));
    assert(btcF_utxo_ledger_count(ledger) == 2u);

    assert(!btcF_utxo_ledger_add(ledger, first, 2u, 0u));
    assert(!btcF_utxo_ledger_add(ledger, first, 2u, BTCF_MAX_SUPPLY_UNITS + 1u));
    assert(!btcF_utxo_ledger_add(NULL, first, 2u, UINT64_C(1)));
    assert(!btcF_utxo_ledger_add(ledger, NULL, 2u, UINT64_C(1)));
    assert(!btcF_utxo_ledger_get(ledger, first, 1u, NULL));

    btcF_utxo_ledger_destroy(ledger);
    btcF_utxo_ledger_destroy(NULL);
    puts("BTCF UTXO ledger tests passed.");
    return 0;
}
