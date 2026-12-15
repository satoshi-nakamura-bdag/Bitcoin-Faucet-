#include "btcF_transaction.h"
#include "btcF_supply.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
int main(void) {
    uint8_t prev[32], unlock[2]={1u,2u}, lock[1]={0x51u}, bytes[128], id1[32], id2[32];
    btcF_tx_input in={{0},7u,unlock,2u,UINT32_C(0xfffffffe)};
    btcF_tx_output out={UINT64_C(125000000),lock,1u};
    btcF_transaction tx={1u,&in,1u,&out,1u,0u};
    memset(prev,0x11,sizeof(prev)); memcpy(in.previous_txid,prev,sizeof(prev));
    assert(btcF_transaction_is_well_formed(&tx));
    assert(btcF_transaction_serialized_size(&tx)==63u);
    assert(btcF_transaction_serialize(&tx,bytes,sizeof(bytes)));
    assert(bytes[0]==1u && bytes[4]==1u);
    assert(memcmp(bytes+5u,prev,32u)==0);
    assert(bytes[37]==7u && bytes[41]==2u && bytes[42]==1u && bytes[43]==2u);
    assert(bytes[44]==0xfeu && bytes[45]==0xffu && bytes[48]==1u);
    assert(btcF_transaction_id(&tx,id1) && btcF_transaction_id(&tx,id2));
    assert(memcmp(id1,id2,32u)==0);
    assert(!btcF_transaction_serialize(&tx,bytes,1u));
    {
        btcF_tx_input decoded_inputs[1];
        btcF_tx_output decoded_outputs[1];
        uint8_t decoded_scripts[16];
        btcF_transaction decoded;
        assert(btcF_transaction_deserialize(
            bytes, btcF_transaction_serialized_size(&tx),
            decoded_inputs, 1u, decoded_outputs, 1u,
            decoded_scripts, sizeof(decoded_scripts), &decoded));
        assert(decoded.version == tx.version && decoded.input_count == 1u &&
               decoded.output_count == 1u && decoded.lock_time == tx.lock_time);
        assert(decoded_inputs[0].unlocking_data_size == 2u);
        assert(memcmp(decoded_inputs[0].unlocking_data, unlock, 2u) == 0);
        assert(decoded_outputs[0].amount == out.amount);
        assert(decoded_outputs[0].locking_data_size == 1u &&
               decoded_outputs[0].locking_data[0] == lock[0]);
        assert(!btcF_transaction_deserialize(
            bytes, btcF_transaction_serialized_size(&tx) - 1u,
            decoded_inputs, 1u, decoded_outputs, 1u,
            decoded_scripts, sizeof(decoded_scripts), &decoded));
        assert(decoded.version == 0u && decoded.inputs == NULL &&
               decoded.outputs == NULL && decoded.input_count == 0u &&
               decoded.output_count == 0u);
        {
            uint8_t noncanonical[128];
            memcpy(noncanonical, bytes, 63u);
            noncanonical[4] = 0xfdu;
            noncanonical[5] = 1u;
            noncanonical[6] = 0u;
            assert(!btcF_transaction_deserialize(
                noncanonical, 65u, decoded_inputs, 1u, decoded_outputs, 1u,
                decoded_scripts, sizeof(decoded_scripts), &decoded));
        }
    }
    {
        btcF_tx_input dup[2]={in,in}; btcF_transaction bad={1u,dup,2u,&out,1u,0u};
        assert(!btcF_transaction_is_well_formed(&bad));
    }
    {
        btcF_tx_output badout={UINT64_C(2100000000000001),lock,1u};
        btcF_transaction bad={1u,&in,1u,&badout,1u,0u};
        assert(!btcF_transaction_is_well_formed(&bad));
    }
    {
        btcF_tx_output outs[2]={out,out};
        outs[0].amount=BTCF_MAX_SUPPLY_UNITS;
        outs[1].amount=BTCF_MAX_SUPPLY_UNITS;
        btcF_transaction bad={1u,&in,1u,outs,2u,0u};
        assert(!btcF_transaction_is_well_formed(&bad));
    }
    {
        uint8_t failed_id[32];
        btcF_transaction invalid={0u,&in,1u,&out,1u,0u};
        memset(failed_id,0xa5,sizeof(failed_id));
        assert(!btcF_transaction_id(&invalid,failed_id));
        {
            size_t i;
            for (i=0u;i<sizeof(failed_id);++i) assert(failed_id[i]==0u);
        }
    }
    assert(!btcF_transaction_is_well_formed(NULL));
    puts("BTCF transaction tests passed."); return 0;
}
