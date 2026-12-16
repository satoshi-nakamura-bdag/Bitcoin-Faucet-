#include "btcn_pon_event_v1.h"
#include <assert.h>
#include <stdint.h>
#include <string.h>

int main(void)
{
    uint8_t seed[32], chain[32], wire[BTCN_PON_EVENT_WIRE_SIZE];
    btcn_pon_event_v1 e, decoded;
    memset(seed, 0x19, sizeof(seed));
    memset(chain, 0x42, sizeof(chain));
    memset(&e, 0, sizeof(e));
    memcpy(e.chain_id, chain, 32u);
    memset(e.event_id, 0x11, 32u);
    memset(e.nonce, 0x22, 32u);
    memset(e.evidence_hash, 0x33, 32u);
    e.epoch = 17u;
    e.role = 2u;
    assert(btcn_pon_event_v1_sign(&e, seed));
    assert(btcn_pon_event_v1_verify(&e, chain, 17u, 17u));
    assert(!btcn_pon_event_v1_verify(&e, chain, 18u, 19u));
    assert(!btcn_pon_event_v1_verify(&e, (const uint8_t[32]){0}, 17u, 17u));
    assert(btcn_pon_event_v1_encode(&e, wire));
    assert(btcn_pon_event_v1_decode(wire, sizeof(wire), chain, 17u, 17u, &decoded));
    assert(memcmp(&e, &decoded, sizeof(e)) == 0);
    wire[137] ^= 1u;
    assert(!btcn_pon_event_v1_decode(wire, sizeof(wire), chain, 17u, 17u, &decoded));
    assert(decoded.epoch == 0u);
    assert(!btcn_pon_event_v1_decode(wire, sizeof(wire)-1u, chain, 17u, 17u, &decoded));
    return 0;
}
