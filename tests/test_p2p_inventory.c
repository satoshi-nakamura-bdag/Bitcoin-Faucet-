#include "btcF_p2p_inventory.h"
#include <assert.h>
#include <stdint.h>
#include <string.h>
int main(void)
{
    btcF_p2p_inventory_item items[2]={{0}},decoded[2]={{0}};
    uint8_t payload[80];size_t written=0u,count=0u;
    items[0].type=BTCF_P2P_INVENTORY_BLOCK;
    items[1].type=BTCF_P2P_INVENTORY_TRANSACTION;
    memset(items[0].hash,0x11,32u);memset(items[1].hash,0x22,32u);
    assert(btcF_p2p_inventory_encode(items,2u,payload,sizeof(payload),&written));
    assert(written==73u);
    assert(btcF_p2p_inventory_decode(payload,written,decoded,2u,&count));
    assert(count==2u);
    assert(decoded[0].type==BTCF_P2P_INVENTORY_TRANSACTION);
    assert(decoded[1].type==BTCF_P2P_INVENTORY_BLOCK);
    assert(memcmp(decoded[0].hash,items[1].hash,32u)==0);
    assert(memcmp(decoded[1].hash,items[0].hash,32u)==0);
    {
        uint8_t unsorted[80];
        memcpy(unsorted, payload, written);
        memcpy(unsorted + 1u, payload + 37u, 36u);
        memcpy(unsorted + 37u, payload + 1u, 36u);
        assert(!btcF_p2p_inventory_decode(unsorted, written, decoded, 2u, &count));
        assert(count==0u);
    }
    assert(!btcF_p2p_inventory_decode(payload,written-1u,decoded,2u,&count));
    assert(count==0u);
    payload[0]=0xfdu;payload[1]=2u;payload[2]=0u;
    assert(!btcF_p2p_inventory_decode(payload,written,decoded,2u,&count));
    items[1]=items[0];written=99u;
    assert(!btcF_p2p_inventory_encode(items,2u,payload,sizeof(payload),&written));
    assert(written==0u);
    items[1].type=99u;
    assert(!btcF_p2p_inventory_encode(items,2u,payload,sizeof(payload),&written));
    assert(!btcF_p2p_inventory_decode(NULL,0u,decoded,2u,&count));
    assert(!btcF_p2p_inventory_decode(payload,0u,decoded,2u,&count));
    return 0;
}
