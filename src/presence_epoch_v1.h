#ifndef BTCN_PRESENCE_EPOCH_V1_H
#define BTCN_PRESENCE_EPOCH_V1_H
#include "presence_reward_v1.h"
#include <stdbool.h>
#include <stddef.h>
#include <string.h>

typedef struct {
    uint8_t device_id[32];
    uint64_t reward;
} btcn_epoch_entry;

/* Caller must authenticate eligibility and finality before settlement.
 * Strict ordering rejects duplicate device IDs. No state changes on failure. */
static inline bool btcn_epoch_validate(uint64_t issued,
    const btcn_epoch_entry *entries, size_t count, uint64_t *next_issued)
{
    if (!next_issued || issued > BTCN_CAP || (count && !entries))
        return false;
    uint64_t total = issued;
    for (size_t i = 0; i < count; ++i) {
        if (i && memcmp(entries[i-1].device_id, entries[i].device_id, 32) >= 0)
            return false;
        uint64_t expected = btcn_presence_reward(issued, count, i);
        if (entries[i].reward != expected || expected > BTCN_CAP - total)
            return false;
        total += expected;
    }
    *next_issued = total;
    return true;
}
#endif
