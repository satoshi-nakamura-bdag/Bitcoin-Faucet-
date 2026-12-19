#include "../src/presence_reward_v1.h"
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
    return 0;
}
