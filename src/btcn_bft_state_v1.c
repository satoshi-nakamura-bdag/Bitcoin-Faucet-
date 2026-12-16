#include "btcn_bft_state_v1.h"
#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <stdlib.h>
#include <string.h>

struct btcn_bft_state_v1 {
    uint8_t chain_id[32];
    btcF_bft_validator *validators;
    uint8_t *prevotes;
    uint8_t *precommits;\n    uint8_t *prevote_seen;\n    uint8_t *precommit_seen;
    size_t validator_count;
    uint64_t height, round, lock_round;
    uint8_t lock_id[32];
    uint8_t committed_id[32];
    bool locked, committed;
};

static bool nz(const uint8_t *p,size_t n){uint8_t v=0;size_t i;for(i=0;i<n;i++)v|=p[i];return v!=0;}
static size_t find_validator(const btcn_bft_state_v1 *s,const btcF_bft_vote *v){
 size_t i;for(i=0;i<s->validator_count;i++)if(CRYPTO_memcmp(s->validators[i].validator_id,v->validator_id,32)==0&&CRYPTO_memcmp(s->validators[i].public_key,v->public_key,32)==0)return i;return SIZE_MAX;
}
btcn_bft_state_v1 *btcn_bft_state_v1_create(const uint8_t chain[32],const btcF_bft_validator *validators,size_t count,uint64_t height){
 btcn_bft_state_v1 *s;size_t i,j;
 if(chain==NULL||validators==NULL||!nz(chain,32)||count==0||count>BTCF_BFT_MAX_VALIDATORS||height==0||count>SIZE_MAX/sizeof(*validators))return NULL;
 for(i=0;i<count;i++){if(!nz(validators[i].validator_id,32)||!nz(validators[i].public_key,32))return NULL;for(j=0;j<i;j++)if(CRYPTO_memcmp(validators[i].validator_id,validators[j].validator_id,32)==0||CRYPTO_memcmp(validators[i].public_key,validators[j].public_key,32)==0)return NULL;}
 s=calloc(1,sizeof(*s));if(!s)return NULL;
 s->validators=malloc(count*sizeof(*validators));s->prevotes=calloc(count,32);s->precommits=calloc(count,32);s->prevote_seen=calloc(count,1);s->precommit_seen=calloc(count,1);
 if(!s->validators||!s->prevotes||!s->precommits||!s->prevote_seen||!s->precommit_seen){btcn_bft_state_v1_destroy(s);return NULL;}
 memcpy(s->chain_id,chain,32);memcpy(s->validators,validators,count*sizeof(*validators));s->validator_count=count;s->height=height;return s;
}
void btcn_bft_state_v1_destroy(btcn_bft_state_v1 *s){if(!s)return;if(s->validators){OPENSSL_cleanse(s->validators,s->validator_count*sizeof(*s->validators));free(s->validators);}if(s->prevotes){OPENSSL_cleanse(s->prevotes,s->validator_count*32);free(s->prevotes);}if(s->precommits){OPENSSL_cleanse(s->precommits,s->validator_count*32);free(s->precommits);}if(s->prevote_seen){OPENSSL_cleanse(s->prevote_seen,s->validator_count);free(s->prevote_seen);}if(s->precommit_seen){OPENSSL_cleanse(s->precommit_seen,s->validator_count);free(s->precommit_seen);}OPENSSL_cleanse(s,sizeof(*s));free(s);}
bool btcn_bft_state_v1_start_round(btcn_bft_state_v1 *s,uint64_t height,uint64_t round){
 if(!s||s->committed||height!=s->height||round<=s->round)return false;
 memset(s->prevotes,0,s->validator_count*32);memset(s->precommits,0,s->validator_count*32);memset(s->prevote_seen,0,s->validator_count);memset(s->precommit_seen,0,s->validator_count);s->round=round;return true;
}
bool btcn_bft_state_v1_has_quorum(const btcn_bft_state_v1 *s,uint8_t step,const uint8_t id[32]){
 const uint8_t *votes;size_t i,count=0;
 if(!s||!id||(step!=BTCF_BFT_PREVOTE&&step!=BTCF_BFT_PRECOMMIT))return false;
 votes=step==BTCF_BFT_PREVOTE?s->prevotes:s->precommits;
 for(i=0;i<s->validator_count;i++)if(CRYPTO_memcmp(votes+i*32,id,32)==0)count++;
 return count>=(s->validator_count*2u)/3u+1u;
}
bool btcn_bft_state_v1_add_vote(btcn_bft_state_v1 *s,const btcF_bft_vote *v){
 size_t index;uint8_t *slot,*seen;bool nil;
 if(!s||!v||s->committed||v->height!=s->height||v->round!=s->round||CRYPTO_memcmp(v->chain_id,s->chain_id,32)!=0||!btcF_bft_vote_verify(v))return false;
 index=find_validator(s,v);if(index==SIZE_MAX)return false;
 slot=(v->step==BTCF_BFT_PREVOTE?s->prevotes:(v->step==BTCF_BFT_PRECOMMIT?s->precommits:NULL));if(!slot)return false;
 slot+=index*32;
 if(nz(slot,32))return CRYPTO_memcmp(slot,v->block_id,32)==0;
 nil=!nz(v->block_id,32);
 if(v->step==BTCF_BFT_PRECOMMIT&&!nil&&(!s->locked||CRYPTO_memcmp(s->lock_id,v->block_id,32)!=0))return false;
 memcpy(slot,v->block_id,32);
 if(v->step==BTCF_BFT_PREVOTE&&!nil&&btcn_bft_state_v1_has_quorum(s,BTCF_BFT_PREVOTE,v->block_id)){memcpy(s->lock_id,v->block_id,32);s->lock_round=s->round;s->locked=true;}
 if(v->step==BTCF_BFT_PRECOMMIT&&!nil&&btcn_bft_state_v1_has_quorum(s,BTCF_BFT_PRECOMMIT,v->block_id)){memcpy(s->committed_id,v->block_id,32);s->committed=true;}
 return true;
}
bool btcn_bft_state_v1_get_lock(const btcn_bft_state_v1 *s,uint8_t id[32],uint64_t *round){if(!s||!id||!round||!s->locked)return false;memcpy(id,s->lock_id,32);*round=s->lock_round;return true;}
bool btcn_bft_state_v1_is_committed(const btcn_bft_state_v1 *s,uint8_t id[32]){if(!s||!id||!s->committed)return false;memcpy(id,s->committed_id,32);return true;}
