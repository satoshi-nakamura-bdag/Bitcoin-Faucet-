#include "btcn_bft_state_v1.h"
#include "btcF_crypto.h"
#include <assert.h>
#include <string.h>

int main(void){
 uint8_t chain[32],seeds[4][32],block[32],lock[32];btcF_bft_validator vals[4];btcF_bft_vote v;btcn_bft_state_v1 *s;size_t i;uint64_t lr;
 memset(chain,0x41,32);memset(block,0x52,32);memset(seeds,0,sizeof(seeds));memset(vals,0,sizeof(vals));
 for(i=0;i<4;i++){memset(seeds[i],(int)(i+1),32);memset(vals[i].validator_id,(int)(i+11),32);assert(btcF_ed25519_public_key(seeds[i],vals[i].public_key));}
 s=btcn_bft_state_v1_create(chain,vals,4,1);assert(s);
 memset(&v,0,sizeof(v));memcpy(v.chain_id,chain,32);v.height=1;v.round=0;v.step=BTCF_BFT_PREVOTE;memcpy(v.block_id,block,32);
 for(i=0;i<3;i++){memcpy(v.validator_id,vals[i].validator_id,32);memcpy(v.public_key,vals[i].public_key,32);assert(btcF_bft_vote_sign(&v,seeds[i]));assert(btcn_bft_state_v1_add_vote(s,&v));}
 assert(btcn_bft_state_v1_get_lock(s,lock,&lr)&&lr==0&&memcmp(lock,block,32)==0);
 v.step=BTCF_BFT_PRECOMMIT;
 for(i=0;i<3;i++){memcpy(v.validator_id,vals[i].validator_id,32);memcpy(v.public_key,vals[i].public_key,32);assert(btcF_bft_vote_sign(&v,seeds[i]));assert(btcn_bft_state_v1_add_vote(s,&v));}
 assert(btcn_bft_state_v1_is_committed(s,lock));
 assert(!btcn_bft_state_v1_start_round(s,1,1));
 btcn_bft_state_v1_destroy(s);return 0;
}
