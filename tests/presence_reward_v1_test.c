#include "../src/presence_epoch_v1.h"
#include <assert.h>
int main(void) {
    assert(btcn_presence_reward(0, 1, 0) == BTCN_EPOCH_REWARD);
    assert(btcn_presence_reward(0, 1000000, 0) == 5000);
    assert(btcn_presence_reward(0, 0, 0) == 0);
    assert(btcn_presence_reward(0, 1, 1) == 0);
    assert(btcn_presence_reward(BTCN_CAP, 1, 0) == 0);
    for (uint64_t n = 1; n <= 1000; ++n) {
        uint64_t sum = 0;
        for (uint64_t i = 0; i < n; ++i) sum += btcn_presence_reward(0,n,i);
        assert(sum == BTCN_EPOCH_REWARD);
    }
    assert(btcn_presence_reward(BTCN_CAP-3,2,0)==2);
    assert(btcn_presence_reward(BTCN_CAP-3,2,1)==1);
    btcn_epoch_entry entries[2] = {{{0}, BTCN_EPOCH_REWARD/2, {2}}, {{1}, BTCN_EPOCH_REWARD/2, {3}}};
    uint64_t next = 0;
    assert(btcn_epoch_validate(0, entries, 2, &next));
    assert(next == BTCN_EPOCH_REWARD);
    entries[1].device_id[0] = 0;
    assert(!btcn_epoch_validate(0, entries, 2, &next));
    entries[1].device_id[0] = 1;
    entries[1].reward++;
    assert(!btcn_epoch_validate(0, entries, 2, &next));
    assert(btcn_epoch_validate(0, NULL, 0, &next));
    assert(next == 0);
    btcn_epoch_state state = {0, 0};
    entries[1].reward = BTCN_EPOCH_REWARD/2;
    assert(!btcn_epoch_apply(&state, 1, entries, 2));
    assert(btcn_epoch_apply(&state, 0, entries, 2));
    assert(!btcn_epoch_apply(&state, 0, entries, 2));
    assert(state.issued == BTCN_EPOCH_REWARD && state.next_epoch == 1);
    assert(btcn_epoch_apply(&state, 1, NULL, 0));
    assert(state.issued == BTCN_EPOCH_REWARD && state.next_epoch == 2);
    return 0;
}
