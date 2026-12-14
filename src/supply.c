#include "btcF_supply.h"

#include <stddef.h>

bool btcF_supply_allocation_is_valid(const btcF_supply_allocation *allocation)
{
    uint64_t total;

    if (allocation == NULL) {
        return false;
    }

    if (allocation->developer_units > BTCF_MAX_SUPPLY_UNITS ||
        allocation->early_market_units > BTCF_MAX_SUPPLY_UNITS ||
        allocation->faucet_budget_units > BTCF_MAX_SUPPLY_UNITS) {
        return false;
    }

    total = allocation->developer_units;
    if (allocation->early_market_units > BTCF_MAX_SUPPLY_UNITS - total) {
        return false;
    }
    total += allocation->early_market_units;

    if (allocation->faucet_budget_units > BTCF_MAX_SUPPLY_UNITS - total) {
        return false;
    }
    total += allocation->faucet_budget_units;

    return total == BTCF_MAX_SUPPLY_UNITS;
}

btcF_supply_allocation btcF_supply_initial_allocation(void)
{
    const btcF_supply_allocation allocation = {
        BTCF_DEVELOPER_ALLOCATION_UNITS,
        BTCF_EARLY_MARKET_RESERVE_UNITS,
        BTCF_FAUCET_BUDGET_UNITS
    };

    return allocation;
}
