#define _POSIX_C_SOURCE 200809L
#include "btcn_block_store_v1.h"
#include "btcn_testnet_v1.h"
#include "btcF_merkle.h"

#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int main(void)
{
    char path[]="/tmp/btcn-block-store-XXXXXX";
    int fd=mkstemp(path);
    btcF_block_header genesis=btcn_testnet_v1_genesis_header();
    btcF_block_header parent;
    btcF_tx_input input;
    btcF_tx_output output;
    btcF_transaction tx;
    btcF_block_v1 block;
    uint8_t previous[32],unlock[1]={0x51u},lock[1]={0xacu};
    uint8_t txid[32],scratch[32],root[32],hash[32],read_hash[32];
    uint8_t *wire,*loaded;
    size_t wire_size,loaded_size=0u;
    btcn_block_store_v1 *store;
    assert(fd>=0);
    close(fd);
    unlink(path);
    memset(previous,0x27,sizeof(previous));
    memset(&input,0,sizeof(input));
    memcpy(input.previous_txid,previous,32u);
    input.unlocking_data=unlock;
    input.unlocking_data_size=sizeof(unlock);
    input.sequence=UINT32_MAX;
    output.amount=1000u;
    output.locking_data=lock;
    output.locking_data_size=sizeof(lock);
    tx.version=1u;
    tx.inputs=&input;
    tx.input_count=1u;
    tx.outputs=&output;
    tx.output_count=1u;
    tx.lock_time=0u;
    assert(btcF_transaction_id(&tx,txid));
    assert(btcF_merkle_root(txid,1u,scratch,sizeof(scratch),root));
    memset(&block,0,sizeof(block));
    parent=genesis;
    block.header.version=BTCF_BLOCK_HEADER_V1_VERSION;
    block.header.height=1u;
    block.header.timestamp=genesis.timestamp+1u;
    assert(btcF_block_header_hash(&parent,block.header.previous_block_hash));
    memcpy(block.header.transaction_merkle_root,root,32u);
    memset(block.header.pof_commitment,0x55,32u);
    block.transactions=&tx;
    block.transaction_count=1u;
    assert(btcF_block_v1_is_well_formed(&block));
    wire_size=btcF_block_v1_serialized_size(&block);
    wire=malloc(wire_size);
    loaded=malloc(wire_size);
    assert(wire!=NULL && loaded!=NULL);
    assert(btcF_block_v1_serialize(&block,wire,wire_size));
    store=btcn_block_store_v1_open(path,&genesis);
    assert(store!=NULL && btcn_block_store_v1_count(store)==0u);
    assert(btcn_block_store_v1_append(store,wire,wire_size,hash));
    assert(btcn_block_store_v1_count(store)==1u);
    assert(btcn_block_store_v1_read(store,hash,loaded,wire_size,&loaded_size));
    assert(loaded_size==wire_size && memcmp(wire,loaded,wire_size)==0);
    btcn_block_store_v1_close(store);
    store=btcn_block_store_v1_open(path,&genesis);
    assert(store!=NULL && btcn_block_store_v1_count(store)==1u);
    assert(btcn_block_store_v1_get_tip(store,&parent) && parent.height==1u);
    assert(btcn_block_store_v1_read(store,hash,loaded,wire_size,&loaded_size));
    assert(loaded_size==wire_size);
    memset(read_hash,0,sizeof(read_hash));
    assert(!btcn_block_store_v1_read(store,read_hash,loaded,wire_size,&loaded_size));
    btcn_block_store_v1_close(store);
    free(loaded);
    free(wire);
    unlink(path);
    return 0;
}
