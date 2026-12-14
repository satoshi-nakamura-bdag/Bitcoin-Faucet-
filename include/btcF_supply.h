#ifndef BTCF_SUPPLY_H
#define BTCF_SUPPLY_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define BTCF_DECIMALS 8u
#define BTCF_BASE_UNITS_PER_COIN UINT64_C(100000000)

#define BTCF_MAX_SUPPLY_COINS UINT64_C(21000000)
#define BTCF_DEVELOPER_ALLOCATION_COINS UINT64_C(1100000)
#define BTCF_EARLY_MARKET_RESERVE_COINS UINT64_C(1000000)
#define BTCF_FAUCET_BUDGET_COINS UINT64_C(18900000)

#define BTCF_MAX_SUPPLY_UNITS \
    (BTCF_MAX_SUPPLY_COINS * BTCF_BASE_UNITS_PER_COIN)
#define BTCF_DEVELOPER_ALLOCATION_UNITS \
    (BTCF_DEVELOPER_ALLOCATION_COINS * BTCF_BASE_UNITS_PER_COIN)
#define BTCF_EARLY_MARKET_RESERVE_UNITS \
    (BTCF_EARLY_MARKET_RESERVE_COINS * BTCF_BASE_UNITS_PER_COIN)
#define BTCF_FAUCET_BUDGET_UNITS \
    (BTCF_FAUCET_BUDGET_COINS * BTCF_BASE_UNITS_PER_COIN)

typedef struct btcF_supply_allocation {
    uint64_t developer_units;
    uint64_t early_market_units;
    uint64_t faucet_budget_units;
} btcF_supply_allocation;

/* Returns true only when all allocations are non-overflowing and sum to the cap. */
bool btcF_supply_allocation_is_valid(const btcF_supply_allocation *allocation);

/* Returns the immutable initial allocation selected for this project. */
btcF_supply_allocation btcF_supply_initial_allocation(void);

#ifdef __cplusplus
}
#endif

#endif
