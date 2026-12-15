#include "btcn_protocol_identity_v2.h"

#include <assert.h>
#include <string.h>

int main(void)
{
    assert(strcmp(BTCN_PROTOCOL_NAMESPACE, "BTCN") == 0);
    assert(strcmp(BTCN_NETWORK_NAME, "Bitcoin Network") == 0);
    assert(strcmp(BTCN_CONSENSUS_ID, "PoNP") == 0);
    assert(strcmp(BTCN_PARTICIPATION_ENGINE_NAME, "V-SHA256") == 0);
    assert(BTCN_PARTICIPATION_GRANTS_BFT_POWER == 0);
    assert(BTCN_VSHA256_CONSENSUS_ACTIVATED == 0);
    return 0;
}
