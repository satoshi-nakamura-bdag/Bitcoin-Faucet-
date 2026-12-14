#include "btcF_device.h"

#include <stddef.h>

bool btcF_device_effective_weight(uint64_t base_weight,
                                 uint32_t multiplier_bps,
                                 uint64_t *effective_weight)
{
    uint64_t whole;
    uint64_t remainder;
    uint64_t fractional;

    if (effective_weight == NULL || base_weight == 0u ||
        multiplier_bps < BTCF_DEVICE_MULTIPLIER_BASE_BPS ||
        multiplier_bps > BTCF_DEVICE_MULTIPLIER_MAX_BPS) {
        return false;
    }

    whole = base_weight * (multiplier_bps /
                           BTCF_DEVICE_MULTIPLIER_BASE_BPS);
    remainder = multiplier_bps % BTCF_DEVICE_MULTIPLIER_BASE_BPS;

    if (whole > UINT64_MAX / BTCF_DEVICE_MULTIPLIER_BASE_BPS) {
        return false;
    }

    /*
     * Split the calculation to avoid overflowing base_weight * multiplier.
     * The fractional product is bounded because remainder < 10000.
     */
    if (base_weight > UINT64_MAX / remainder && remainder != 0u) {
        return false;
    }
    fractional = (base_weight * remainder) /
                 BTCF_DEVICE_MULTIPLIER_BASE_BPS;

    if (whole > UINT64_MAX - fractional) {
        return false;
    }

    *effective_weight = whole + fractional;
    return *effective_weight != 0u;
}
