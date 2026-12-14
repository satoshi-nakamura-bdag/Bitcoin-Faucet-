#include "btcF_device.h"

#include <stddef.h>

bool btcF_device_effective_weight(uint64_t base_weight,
                                 uint32_t multiplier_bps,
                                 uint64_t *effective_weight)
{
    uint64_t factor;
    uint64_t remainder;
    uint64_t whole;
    uint64_t fractional_whole;
    uint64_t fractional_remainder;
    uint64_t fractional;

    if (effective_weight == NULL || base_weight == 0u ||
        multiplier_bps < BTCF_DEVICE_MULTIPLIER_BASE_BPS ||
        multiplier_bps > BTCF_DEVICE_MULTIPLIER_MAX_BPS) {
        return false;
    }

    factor = multiplier_bps / BTCF_DEVICE_MULTIPLIER_BASE_BPS;
    remainder = multiplier_bps % BTCF_DEVICE_MULTIPLIER_BASE_BPS;

    if (base_weight > UINT64_MAX / factor) {
        return false;
    }
    whole = base_weight * factor;

    /*
     * Compute base_weight * remainder / 10000 without an overflowing
     * intermediate product. All arithmetic is integer-only and deterministic.
     */
    fractional_whole = base_weight / BTCF_DEVICE_MULTIPLIER_BASE_BPS;
    fractional_remainder = base_weight % BTCF_DEVICE_MULTIPLIER_BASE_BPS;

    if (remainder != 0u &&
        fractional_whole > UINT64_MAX / remainder) {
        return false;
    }
    fractional = fractional_whole * remainder;
    fractional += (fractional_remainder * remainder) /
                  BTCF_DEVICE_MULTIPLIER_BASE_BPS;

    if (whole > UINT64_MAX - fractional) {
        return false;
    }

    *effective_weight = whole + fractional;
    return *effective_weight != 0u;
}
