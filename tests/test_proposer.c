#include "btcF_proposer.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    uint8_t chain[32], seed[32], candidates[4][32];
    btcF_proposer_proof proof;
    size_t i;
    memset(chain, 0x11, sizeof(chain));
    memset(seed, 0x22, sizeof(seed));
    memset(candidates, 0, sizeof(candidates));
    for (i = 0u; i < 4u; ++i) candidates[i][31] = (uint8_t)(i + 1u);

    assert(btcF_proposer_select(chain, 3u, 9u, &candidates[0][0], 4u,
                                seed, &proof));
    assert(proof.selected_index < 4u);
    assert(btcF_proposer_verify(chain, 3u, 9u, &candidates[0][0], 4u,
                                &proof));
    assert(!btcF_proposer_verify(chain, 3u, 10u, &candidates[0][0], 4u,
                                 &proof));
    candidates[1][31] = 22u;
    assert(!btcF_proposer_verify(chain, 3u, 9u, &candidates[0][0], 4u,
                                 &proof));
    puts("BTCF proposer selection tests passed.");
    return 0;
}
