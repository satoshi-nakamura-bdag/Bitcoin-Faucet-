#include "btcn_amount.h"

#include "btcn_supply.h"

#include <inttypes.h>
#include <stdio.h>
#include <string.h>

bool btcn_amount_parse(const char *text, btcn_amount *amount)
{
    uint64_t whole = 0u;
    uint64_t fractional = 0u;
    uint64_t scale = UINT64_C(10000000);
    size_t index = 0u;
    size_t fractional_digits = 0u;
    bool has_fraction = false;
    btcn_amount parsed;

    if (text == NULL || amount == NULL || text[0] == '\0') {
        return false;
    }

    while (text[index] >= '0' && text[index] <= '9') {
        const uint64_t digit = (uint64_t)(text[index] - '0');

        if (whole > BTCN_MAX_SUPPLY_COINS / UINT64_C(10) ||
            (whole == BTCN_MAX_SUPPLY_COINS / UINT64_C(10) &&
             digit > BTCN_MAX_SUPPLY_COINS % UINT64_C(10))) {
            return false;
        }
        whole = whole * UINT64_C(10) + digit;
        ++index;
    }

    if (index == 0u) {
        return false;
    }

    if (text[index] == '.') {
        has_fraction = true;
        ++index;

        while (text[index] >= '0' && text[index] <= '9') {
            if (fractional_digits >= BTCN_DECIMALS) {
                return false;
            }
            fractional += (uint64_t)(text[index] - '0') * scale;
            scale /= UINT64_C(10);
            ++fractional_digits;
            ++index;
        }

        if (fractional_digits == 0u) {
            return false;
        }
    }

    if (text[index] != '\0') {
        return false;
    }

    (void)has_fraction;
    parsed = whole * BTCN_BASE_UNITS_PER_COIN + fractional;
    if (parsed > BTCN_MAX_SUPPLY_UNITS) {
        return false;
    }

    *amount = parsed;
    return true;
}

bool btcn_amount_format(btcn_amount amount, char *buffer, size_t buffer_size)
{
    char temporary[BTCN_AMOUNT_MAX_TEXT_LENGTH + 1u];
    const uint64_t whole = amount / BTCN_BASE_UNITS_PER_COIN;
    const uint64_t fractional = amount % BTCN_BASE_UNITS_PER_COIN;
    int written;

    if (buffer == NULL || amount > BTCN_MAX_SUPPLY_UNITS) {
        return false;
    }

    written = snprintf(temporary, sizeof(temporary), "%" PRIu64 ".%08" PRIu64,
                      whole, fractional);
    if (written < 0 || (size_t)written >= sizeof(temporary) ||
        buffer_size <= (size_t)written) {
        return false;
    }

    memcpy(buffer, temporary, (size_t)written + 1u);
    return true;
}
