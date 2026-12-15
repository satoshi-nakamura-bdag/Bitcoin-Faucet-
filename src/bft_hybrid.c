#include "btcF_bft_hybrid.h"
#include "btcF_crypto.h"
#include "btcF_post_quantum.h"
#include <openssl/crypto.h>
#include <string.h>

static const uint8_t magic[8] = {'B','T','C','F','B','F','T','2'};
static const uint8_t domain[] = "BTCF-BFT-HYBRID-VOTE-V2";

static bool nonzero(const uint8_t *p, size_t n) {
    size_t i; uint8_t v = 0u;
    if (p == NULL) return false;
    for (i = 0u; i < n; ++i) v |= p[i];
    return v != 0u;
}
static void w16(uint8_t *p, uint16_t v) { p[0]=(uint8_t)v; p[1]=(uint8_t)(v>>8u); }
static void w32(uint8_t *p, uint32_t v) {
    p[0]=(uint8_t)v; p[1]=(uint8_t)(v>>8u); p[2]=(uint8_t)(v>>16u); p[3]=(uint8_t)(v>>24u);
}
static void w64(uint8_t *p, uint64_t v) { size_t i; for(i=0;i<8u;++i){p[i]=(uint8_t)v;v>>=8u;} }
static uint16_t r16(const uint8_t *p) { return (uint16_t)((uint16_t)p[0]|((uint16_t)p[1]<<8u)); }
static uint32_t r32(const uint8_t *p) { return (uint32_t)p[0]|((uint32_t)p[1]<<8u)|((uint32_t)p[2]<<16u)|((uint32_t)p[3]<<24u); }
static uint64_t r64(const uint8_t *p) { uint64_t v=0u; size_t i; for(i=0;i<8u;++i)v|=(uint64_t)p[i]<<(8u*i); return v; }

static bool context_valid(const btcF_bft_hybrid_vote *v) {
    return v != NULL &&
        (v->step == BTCF_BFT_HYBRID_PREVOTE || v->step == BTCF_BFT_HYBRID_PRECOMMIT) &&
        v->height != 0u && nonzero(v->chain_id,32u) && nonzero(v->block_id,32u) &&
        nonzero(v->validator_id,32u) && nonzero(v->ed25519_public_key,32u) &&
        v->ml_dsa_public_key_der != NULL && v->ml_dsa_public_key_der_size > 0u &&
        v->ml_dsa_public_key_der_size <= BTCF_BFT_HYBRID_MAX_PUBLIC_KEY_DER;
}
static bool build_message(const btcF_bft_hybrid_vote *v, uint8_t **out, size_t *out_size) {
    const size_t ds=sizeof(domain)-1u, fixed=147u;
    size_t total, o=0u; uint8_t *p;
    if(out==NULL||out_size==NULL||!context_valid(v)||v->ml_dsa_public_key_der_size>UINT16_MAX||
       v->ml_dsa_public_key_der_size>SIZE_MAX-ds-fixed) return false;
    total=ds+fixed+v->ml_dsa_public_key_der_size;
    p=OPENSSL_malloc(total); if(p==NULL)return false;
    memcpy(p+o,domain,ds);o+=ds;
    memcpy(p+o,v->chain_id,32u);o+=32u;
    w64(p+o,v->height);o+=8u; w64(p+o,v->round);o+=8u;
    p[o++]=v->step; memcpy(p+o,v->block_id,32u);o+=32u;
    memcpy(p+o,v->validator_id,32u);o+=32u;
    memcpy(p+o,v->ed25519_public_key,32u);o+=32u;
    w16(p+o,(uint16_t)v->ml_dsa_public_key_der_size);o+=2u;
    memcpy(p+o,v->ml_dsa_public_key_der,v->ml_dsa_public_key_der_size);o+=v->ml_dsa_public_key_der_size;
    if(o!=total){OPENSSL_clear_free(p,total);return false;}
    *out=p;*out_size=total;return true;
}

bool btcF_bft_hybrid_vote_sign(btcF_bft_hybrid_vote *v,
    const uint8_t ed_seed[32], const uint8_t *pq_private, size_t pq_private_size,
    uint8_t *pq_sig_out, size_t pq_sig_capacity) {
    uint8_t derived[32], ed_sig[64], *msg=NULL; size_t msg_size=0u,pq_sig_size=0u; bool ok=false;
    if(v==NULL||ed_seed==NULL||pq_private==NULL||pq_private_size==0u||pq_sig_out==NULL||pq_sig_capacity==0u)return false;
    OPENSSL_cleanse(v->ed25519_signature,64u);v->ml_dsa_signature=NULL;v->ml_dsa_signature_size=0u;
    if(!btcF_ed25519_public_key(ed_seed,derived)||CRYPTO_memcmp(derived,v->ed25519_public_key,32u)!=0||
       !build_message(v,&msg,&msg_size))goto done;
    if(!btcF_ed25519_sign(ed_seed,msg,msg_size,ed_sig)||
       !btcF_pq_ml_dsa_65_sign(pq_private,pq_private_size,msg,msg_size,pq_sig_out,pq_sig_capacity,&pq_sig_size)||
       pq_sig_size==0u||pq_sig_size>BTCF_BFT_HYBRID_MAX_SIGNATURE||
       !btcF_pq_ml_dsa_65_verify(v->ml_dsa_public_key_der,v->ml_dsa_public_key_der_size,msg,msg_size,pq_sig_out,pq_sig_size))goto done;
    memcpy(v->ed25519_signature,ed_sig,64u);v->ml_dsa_signature=pq_sig_out;v->ml_dsa_signature_size=pq_sig_size;ok=true;
done:
    if(!ok){OPENSSL_cleanse(pq_sig_out,pq_sig_capacity);OPENSSL_cleanse(v->ed25519_signature,64u);v->ml_dsa_signature=NULL;v->ml_dsa_signature_size=0u;}
    OPENSSL_cleanse(derived,sizeof(derived));OPENSSL_cleanse(ed_sig,sizeof(ed_sig));OPENSSL_clear_free(msg,msg_size);return ok;
}

bool btcF_bft_hybrid_vote_verify(const btcF_bft_hybrid_vote *v) {
    uint8_t *msg=NULL;size_t msg_size=0u;bool ok=false;
    if(v==NULL||v->ml_dsa_signature==NULL||v->ml_dsa_signature_size==0u||
       v->ml_dsa_signature_size>BTCF_BFT_HYBRID_MAX_SIGNATURE||!build_message(v,&msg,&msg_size))return false;
    ok=btcF_ed25519_verify(v->ed25519_public_key,msg,msg_size,v->ed25519_signature)&&
       btcF_pq_ml_dsa_65_verify(v->ml_dsa_public_key_der,v->ml_dsa_public_key_der_size,msg,msg_size,
                                v->ml_dsa_signature,v->ml_dsa_signature_size);
    OPENSSL_clear_free(msg,msg_size);return ok;
}

bool btcF_bft_hybrid_vote_encode(const btcF_bft_hybrid_vote *v,uint8_t *out,size_t cap,size_t *out_size) {
    size_t total,o=0u;
    if (out_size == NULL) return false;
    *out_size = 0u;
    if(out==NULL||!btcF_bft_hybrid_vote_verify(v)||v->ml_dsa_signature_size>UINT32_MAX)return false;
    total=BTCF_BFT_HYBRID_VOTE_FIXED_SIZE+v->ml_dsa_public_key_der_size+v->ml_dsa_signature_size;
    if(total>cap||total>BTCF_BFT_HYBRID_MAX_VOTE_SIZE)return false;
    memcpy(out+o,magic,8u);o+=8u;w16(out+o,2u);o+=2u;out[o++]=v->step;out[o++]=0u;
    memcpy(out+o,v->chain_id,32u);o+=32u;w64(out+o,v->height);o+=8u;w64(out+o,v->round);o+=8u;
    memcpy(out+o,v->block_id,32u);o+=32u;memcpy(out+o,v->validator_id,32u);o+=32u;
    memcpy(out+o,v->ed25519_public_key,32u);o+=32u;w16(out+o,(uint16_t)v->ml_dsa_public_key_der_size);o+=2u;
    memcpy(out+o,v->ml_dsa_public_key_der,v->ml_dsa_public_key_der_size);o+=v->ml_dsa_public_key_der_size;
    memcpy(out+o,v->ed25519_signature,64u);o+=64u;w32(out+o,(uint32_t)v->ml_dsa_signature_size);o+=4u;
    memcpy(out+o,v->ml_dsa_signature,v->ml_dsa_signature_size);o+=v->ml_dsa_signature_size;
    if (o != total) return false;
    *out_size = total;
    return true;
}

bool btcF_bft_hybrid_vote_decode(const uint8_t *in,size_t n,btcF_bft_hybrid_vote *v) {
    btcF_bft_hybrid_vote d;size_t o=0u,pk_n,sig_n;
    if (v == NULL) return false;
    memset(v, 0, sizeof(*v));
    memset(&d, 0, sizeof(d));
    if(in==NULL||n<BTCF_BFT_HYBRID_VOTE_FIXED_SIZE||n>BTCF_BFT_HYBRID_MAX_VOTE_SIZE||memcmp(in,magic,8u)!=0)return false;
    o=8u;if(r16(in+o)!=2u)return false;o+=2u;d.step=in[o++];if(in[o++]!=0u)return false;
    memcpy(d.chain_id,in+o,32u);o+=32u;d.height=r64(in+o);o+=8u;d.round=r64(in+o);o+=8u;
    memcpy(d.block_id,in+o,32u);o+=32u;memcpy(d.validator_id,in+o,32u);o+=32u;
    memcpy(d.ed25519_public_key,in+o,32u);o+=32u;pk_n=r16(in+o);o+=2u;
    if(pk_n==0u||pk_n>BTCF_BFT_HYBRID_MAX_PUBLIC_KEY_DER||pk_n>n-o||
       n-o-pk_n<68u)return false;
    d.ml_dsa_public_key_der=in+o;d.ml_dsa_public_key_der_size=pk_n;o+=pk_n;
    memcpy(d.ed25519_signature,in+o,64u);o+=64u;sig_n=r32(in+o);o+=4u;
    if(sig_n==0u||sig_n>BTCF_BFT_HYBRID_MAX_SIGNATURE||sig_n!=n-o)return false;
    d.ml_dsa_signature=in+o;d.ml_dsa_signature_size=sig_n;
    if (!btcF_bft_hybrid_vote_verify(&d)) return false;
    *v = d;
    return true;
}

bool btcF_bft_hybrid_certificate_verify(const btcF_bft_hybrid_vote *votes,size_t vote_n,
    const btcF_bft_hybrid_validator *validators,size_t validator_n,size_t required) {
    size_t i,j;const btcF_bft_hybrid_vote *first;
    if(votes==NULL||validators==NULL||vote_n==0u||validator_n==0u||
       validator_n>BTCF_BFT_HYBRID_MAX_VALIDATORS||vote_n>validator_n||
       required==0u||required>validator_n||vote_n<required)return false;
    for(i=0u;i<validator_n;++i){
        if(!nonzero(validators[i].validator_id,32u)||!nonzero(validators[i].ed25519_public_key,32u)||
           validators[i].ml_dsa_public_key_der==NULL||validators[i].ml_dsa_public_key_der_size==0u||
           validators[i].ml_dsa_public_key_der_size>BTCF_BFT_HYBRID_MAX_PUBLIC_KEY_DER)return false;
        for(j=0u;j<i;++j){
            if(CRYPTO_memcmp(validators[i].validator_id,validators[j].validator_id,32u)==0||
               CRYPTO_memcmp(validators[i].ed25519_public_key,validators[j].ed25519_public_key,32u)==0||
               (validators[i].ml_dsa_public_key_der_size==validators[j].ml_dsa_public_key_der_size&&
                CRYPTO_memcmp(validators[i].ml_dsa_public_key_der,validators[j].ml_dsa_public_key_der,
                              validators[i].ml_dsa_public_key_der_size)==0))return false;
        }
    }
    first=&votes[0];
    for(i=0u;i<vote_n;++i){
        bool member=false;
        if(!btcF_bft_hybrid_vote_verify(&votes[i])||votes[i].height!=first->height||
           votes[i].round!=first->round||votes[i].step!=first->step||
           CRYPTO_memcmp(votes[i].chain_id,first->chain_id,32u)!=0||
           CRYPTO_memcmp(votes[i].block_id,first->block_id,32u)!=0)return false;
        for(j=0u;j<validator_n;++j){
            if(CRYPTO_memcmp(votes[i].validator_id,validators[j].validator_id,32u)==0&&
               CRYPTO_memcmp(votes[i].ed25519_public_key,validators[j].ed25519_public_key,32u)==0&&
               votes[i].ml_dsa_public_key_der_size==validators[j].ml_dsa_public_key_der_size&&
               CRYPTO_memcmp(votes[i].ml_dsa_public_key_der,validators[j].ml_dsa_public_key_der,
                             votes[i].ml_dsa_public_key_der_size)==0){member=true;break;}
        }
        if(!member)return false;
        for(j=0u;j<i;++j)if(CRYPTO_memcmp(votes[i].validator_id,votes[j].validator_id,32u)==0)return false;
    }
    return true;
}
