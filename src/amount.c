#include "btcF_amount.h"

#include "btcF_supply.h"

#include <inttypes.h>
#include <stdio.h>
#include <string.h>

bool btcF_amount_parse(const char *text, btcF_amount *amount)
{
    uint64_t whole = 0u;
    uint64_t fractional = 0u;
    uint64_t scale = UINT64_C(10000000);
    size_t index = 0u;
    size_t fractional_digits = 0u;
    bool has_fraction = false;
    btcF_amount parsed;

    if (text == NULL || amount == NULL || text[0] == '\0') {
        return false;
    }

    while (text[index] >= '0' && text[index] <= '9') {
        const uint64_t digit = (uint64_t)(text[index] - '0');

        if (whole > BTCF_MAX_SUPPLY_COINS / UINT64_C(10) ||
            (whole == BTCF_MAX_SUPPLY_COINS / UINT64_C(10) &&
             digit > BTCF_MAX_SUPPLY_COINS % UINT64_C(10))) {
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
            if (fractional_digits >= BTCF_DECIMALS) {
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
    parsed = whole * BTCF_BASE_UNITS_PER_COIN + fractional;
    if (parsed > BTCF_MAX_SUPPLY_UNITS) {
        return false;
    }

    *amount = parsed;
    return true;
}

bool btcF_amount_format(btcF_amount amount, char *buffer, size_t buffer_size)
{
    char temporary[BTCF_AMOUNT_MAX_TEXT_LENGTH + 1u];
    const uint64_t whole = amount / BTCF_BASE_UNITS_PER_COIN;
    const uint64_t fractional = amount % BTCF_BASE_UNITS_PER_COIN;
    int written;

    if (buffer == NULL || amount > BTCF_MAX_SUPPLY_UNITS) {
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
