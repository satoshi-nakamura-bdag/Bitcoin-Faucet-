#ifndef BTCN_PRESENCE_REWARD_V1_H
#define BTCN_PRESENCE_REWARD_V1_H
#include "../include/btcn_protocol.h"
/* Inputs must come from finalized consensus state. Rank is the zero-based
 * position in the canonical sorted, deduplicated eligible device list.
 * No eligible devices means no issuance. */
static inline uint64_t btcn_presence_reward(uint64_t issued, uint64_t count, uint64_t rank) {
    if (issued >= BTCN_CAP || count == 0 || rank >= count) return 0;
    uint64_t remaining = BTCN_CAP - issued;
    uint64_t budget = remaining < BTCN_EPOCH_REWARD ? remaining : BTCN_EPOCH_REWARD;
    return budget / count + (rank < budget % count ? 1 : 0);
}
#endif
