#include "btcF_device.h"

#include <stdint.h>
#include <stdio.h>

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>

int main(void)
{
    uint64_t weight = 0u;

    assert(btcF_device_effective_weight(
        UINT64_C(100), BTCF_DEVICE_MULTIPLIER_BASE_BPS, &weight));
    assert(weight == UINT64_C(100));

    assert(btcF_device_effective_weight(UINT64_C(100), UINT32_C(15000),
                                        &weight));
    assert(weight == UINT64_C(150));

    assert(btcF_device_effective_weight(
        UINT64_C(100), BTCF_DEVICE_MULTIPLIER_MAX_BPS, &weight));
    assert(weight == UINT64_C(200));

    assert(!btcF_device_effective_weight(UINT64_C(100), UINT32_C(9999),
                                         &weight));
    assert(!btcF_device_effective_weight(UINT64_C(100), UINT32_C(20001),
                                         &weight));
    assert(!btcF_device_effective_weight(0u, UINT32_C(10000), &weight));
    assert(!btcF_device_effective_weight(UINT64_C(100), UINT32_C(10000),
                                         NULL));

    /* Preserve the exact maximum at 1x without overflowing. */
    assert(btcF_device_effective_weight(
        UINT64_MAX, BTCF_DEVICE_MULTIPLIER_BASE_BPS, &weight));
    assert(weight == UINT64_MAX);

    /* Reject arithmetic overflow instead of wrapping the result. */
    weight = UINT64_C(77);
    assert(!btcF_device_effective_weight(UINT64_MAX, UINT32_C(10001),
                                         &weight));
    assert(weight == UINT64_C(77));
    assert(!btcF_device_effective_weight(UINT64_MAX, UINT32_C(19999),
                                         &weight));
    assert(weight == UINT64_C(77));

    puts("BTCF device weight tests passed.");
    return 0;
}
