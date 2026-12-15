#include "btcn_participation_event_v2.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    btcn_participation_event_v2 event;
    uint8_t first[BTCN_PARTICIPATION_EVENT_COMMITMENT_SIZE];
    uint8_t second[BTCN_PARTICIPATION_EVENT_COMMITMENT_SIZE];

    memset(&event, 0, sizeof(event));
    memset(event.chain_id, 0x11, sizeof(event.chain_id));
    memset(event.subject_id, 0x22, sizeof(event.subject_id));
    memset(event.event_id, 0x33, sizeof(event.event_id));
    memset(event.nonce, 0x44, sizeof(event.nonce));
    event.epoch = 5u;
    event.role = BTCN_PARTICIPATION_ROLE_PARTICIPANT;

    assert(btcn_participation_event_v2_commitment(&event, first));
    assert(btcn_participation_event_v2_commitment(&event, second));
    assert(memcmp(first, second, sizeof(first)) == 0);

    ++event.epoch;
    assert(btcn_participation_event_v2_commitment(&event, second));
    assert(memcmp(first, second, sizeof(first)) != 0);

    event.epoch = 5u;
    event.role = (btcn_participation_role)99;
    assert(!btcn_participation_event_v2_commitment(&event, second));

    event.role = BTCN_PARTICIPATION_ROLE_PARTICIPANT;
    memset(event.nonce, 0, sizeof(event.nonce));
    assert(!btcn_participation_event_v2_commitment(&event, second));

    assert(!btcn_participation_event_v2_commitment(NULL, second));
    assert(!btcn_participation_event_v2_commitment(&event, NULL));

    puts("BTCN V2 participation event commitment tests passed.");
    return 0;
}
