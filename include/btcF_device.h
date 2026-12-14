#ifndef BTCF_DEVICE_H
#define BTCF_DEVICE_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define BTCF_DEVICE_MULTIPLIER_BASE_BPS UINT32_C(10000)
#define BTCF_DEVICE_MULTIPLIER_MAX_BPS UINT32_C(20000)

/*
 * Calculate a bounded participation weight. This is not a block-production
 * right and does not guarantee a reward. The 2x ceiling is a provisional
 * policy parameter that must be ratified in the consensus specification
 * before activation on a public network.
 */
bool btcF_device_effective_weight(uint64_t base_weight,
                                 uint32_t multiplier_bps,
                                 uint64_t *effective_weight);

#ifdef __cplusplus
}
#endif

#endif
