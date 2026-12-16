#define _POSIX_C_SOURCE 200809L
#include "btcn_block_store_v1.h"
#include "btcn_header_store.h"
#include "btcn_testnet_v1.h"
#include "btcF_merkle.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int seed(const char *bp,const char *hp){
 btcF_block_header g=btcn_testnet_v1_genesis_header(),h;
 btcF_tx_input in; btcF_tx_output out; btcF_transaction tx; btcF_block_v1 b;
 uint8_t prev[32],u[1]={0x51},l[1]={0xac},id[32],scratch[32],root[32],hash[32];
 uint8_t *wire; size_t n; btcn_block_store_v1 *bs; btcn_header_store *hs;
 memset(prev,0x27,32); memset(&in,0,sizeof(in)); memcpy(in.previous_txid,prev,32);
 in.unlocking_data=u;in.unlocking_data_size=1;in.sequence=UINT32_MAX;
 out.amount=1000;out.locking_data=l;out.locking_data_size=1;
 tx.version=1;tx.inputs=&in;tx.input_count=1;tx.outputs=&out;tx.output_count=1;tx.lock_time=0;
 if(!btcF_transaction_id(&tx,id)||!btcF_merkle_root(id,1,scratch,32,root))return 0;
 memset(&b,0,sizeof(b));b.header.version=1;b.header.height=1;b.header.timestamp=g.timestamp+1;
 if(!btcF_block_header_hash(&g,b.header.previous_block_hash))return 0;
 memcpy(b.header.transaction_merkle_root,root,32);memset(b.header.pof_commitment,0x55,32);
 b.transactions=&tx;b.transaction_count=1;if(!btcF_block_v1_is_well_formed(&b))return 0;
 n=btcF_block_v1_serialized_size(&b);wire=malloc(n);if(!wire||!btcF_block_v1_serialize(&b,wire,n)){free(wire);return 0;}
 bs=btcn_block_store_v1_open(bp,&g);hs=btcn_header_store_open(hp,&g);
 if(!bs||!hs){btcn_block_store_v1_close(bs);btcn_header_store_close(hs);free(wire);return 0;}
 h=b.header;
 if(!btcn_block_store_v1_append(bs,wire,n,hash)||!btcn_header_store_append(hs,&h)){btcn_block_store_v1_close(bs);btcn_header_store_close(hs);free(wire);return 0;}
 btcn_block_store_v1_close(bs);btcn_header_store_close(hs);free(wire);return 1;
}
static int check(const char *p){btcF_block_header g=btcn_testnet_v1_genesis_header(),tip;btcn_block_store_v1*s=btcn_block_store_v1_open(p,&g);int ok=s&&btcn_block_store_v1_count(s)==1&&btcn_block_store_v1_get_tip(s,&tip)&&tip.height==1;btcn_block_store_v1_close(s);return ok;}
int main(int argc,char**argv){if(argc==4&&!strcmp(argv[1],"seed"))return seed(argv[2],argv[3])?0:1;if(argc==3&&!strcmp(argv[1],"check"))return check(argv[2])?0:1;fprintf(stderr,"Usage: %s seed BLOCKS HEADERS | check BLOCKS\n",argv[0]);return 2;}
