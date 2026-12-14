#include "btcF_supply.h"

#include <assert.h>
#include <stdio.h>

int main(void)
{
    btcF_supply_allocation allocation = btcF_supply_initial_allocation();

    assert(btcF_supply_allocation_is_valid(&allocation));
    assert(allocation.developer_units == UINT64_C(110000000000000));
    assert(allocation.early_market_units == UINT64_C(100000000000000));
    assert(allocation.faucet_budget_units == UINT64_C(1890000000000000));

    allocation.faucet_budget_units -= BTCF_BASE_UNITS_PER_COIN;
    assert(!btcF_supply_allocation_is_valid(&allocation));

    allocation = btcF_supply_initial_allocation();
    allocation.developer_units = BTCF_MAX_SUPPLY_UNITS;
    assert(!btcF_supply_allocation_is_valid(&allocation));

    assert(!btcF_supply_allocation_is_valid(NULL));

    puts("BTCF supply invariant tests passed.");
    return 0;
}
