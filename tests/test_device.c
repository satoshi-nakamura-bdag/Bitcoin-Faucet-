#include "btcF_device.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "CHECK failed: %s (%s:%d)\\n", #condition, __FILE__, __LINE__); \
        abort(); \
    } \
} while (0)

int main(void)
{
    uint64_t weight = 0u;

    CHECK(btcF_device_effective_weight(
        UINT64_C(100), BTCF_DEVICE_MULTIPLIER_BASE_BPS, &weight));
    CHECK(weight == UINT64_C(100));

    CHECK(btcF_device_effective_weight(UINT64_C(100), UINT32_C(15000),
                                        &weight));
    CHECK(weight == UINT64_C(150));

    CHECK(btcF_device_effective_weight(
        UINT64_C(100), BTCF_DEVICE_MULTIPLIER_MAX_BPS, &weight));
    CHECK(weight == UINT64_C(200));

    CHECK(!btcF_device_effective_weight(UINT64_C(100), UINT32_C(9999),
                                         &weight));
    CHECK(!btcF_device_effective_weight(UINT64_C(100), UINT32_C(20001),
                                         &weight));
    CHECK(!btcF_device_effective_weight(0u, UINT32_C(10000), &weight));
    CHECK(!btcF_device_effective_weight(UINT64_C(100), UINT32_C(10000),
                                         NULL));

    /* Preserve the exact maximum at 1x without overflowing. */
    CHECK(btcF_device_effective_weight(
        UINT64_MAX, BTCF_DEVICE_MULTIPLIER_BASE_BPS, &weight));
    CHECK(weight == UINT64_MAX);

    /* Reject arithmetic overflow instead of wrapping the result. */
    weight = UINT64_C(77);
    CHECK(!btcF_device_effective_weight(UINT64_MAX, UINT32_C(10001),
                                         &weight));
    CHECK(weight == UINT64_C(77));
    CHECK(!btcF_device_effective_weight(UINT64_MAX, UINT32_C(19999),
                                         &weight));
    CHECK(weight == UINT64_C(77));

    puts("BTCF device weight tests passed.");
    return 0;
}
