#ifndef BTCN_PRESENCE_EPOCH_V1_H
#define BTCN_PRESENCE_EPOCH_V1_H
#include "presence_reward_v1.h"
#include <stdbool.h>
#include <stddef.h>
#include <string.h>

typedef struct {
    uint8_t device_id[32];
    uint64_t reward;
    uint8_t reward_address[32];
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
/* Settlement state must be persisted atomically with the finalized ledger.
 * The caller authenticates the certificate and eligible set first. */
typedef struct {
    uint64_t next_epoch;
    uint64_t issued;
} btcn_epoch_state;

static inline bool btcn_epoch_apply(btcn_epoch_state *state, uint64_t epoch,
    const btcn_epoch_entry *entries, size_t count)
{
    uint64_t next;
    if (!state || epoch != state->next_epoch || epoch == UINT64_MAX ||
        !btcn_epoch_validate(state->issued, entries, count, &next))
        return false;
    state->issued = next;
    state->next_epoch = epoch + 1;
    return true;
}
#endif
