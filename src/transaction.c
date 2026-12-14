#include "btcF_transaction.h"
#include "btcF_supply.h"
#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <stdlib.h>
#include <string.h>
static size_t compact_size_length(uint64_t v) {
    if (v < 253u) return 1u;
    if (v <= UINT64_C(0xffff)) return 3u;
    if (v <= UINT64_C(0xffffffff)) return 5u;
    return 9u;
}
static void write_u32(uint8_t *p, uint32_t v) {
    size_t i; for (i=0u;i<4u;++i) { p[i]=(uint8_t)(v&255u); v>>=8u; }
}
static void write_u64(uint8_t *p, uint64_t v) {
    size_t i; for (i=0u;i<8u;++i) { p[i]=(uint8_t)(v&255u); v>>=8u; }
}
static size_t write_compact(uint8_t *p, uint64_t v) {
    if (v<253u) { p[0]=(uint8_t)v; return 1u; }
    if (v<=UINT64_C(0xffff)) { p[0]=0xfdu; p[1]=(uint8_t)v; p[2]=(uint8_t)(v>>8u); return 3u; }
    if (v<=UINT64_C(0xffffffff)) { p[0]=0xfeu; write_u32(p+1u,(uint32_t)v); return 5u; }
    p[0]=0xffu; write_u64(p+1u,v); return 9u;
}
size_t btcF_transaction_serialized_size(const btcF_transaction *tx) {
    size_t size, i;
    if (tx==NULL || tx->inputs==NULL || tx->outputs==NULL ||
        tx->input_count==0u || tx->output_count==0u ||
        tx->input_count>BTCF_TX_MAX_INPUTS ||
        tx->output_count>BTCF_TX_MAX_OUTPUTS) return 0u;
    size=4u+compact_size_length((uint64_t)tx->input_count)+compact_size_length((uint64_t)tx->output_count)+4u;
    for(i=0u;i<tx->input_count;++i) {
        size_t n=36u+compact_size_length((uint64_t)tx->inputs[i].unlocking_data_size)+tx->inputs[i].unlocking_data_size+4u;
        if(n>BTCF_TX_MAX_SIZE || size>BTCF_TX_MAX_SIZE-n) return 0u;
        size+=n;
    }
    for(i=0u;i<tx->output_count;++i) {
        size_t n=8u+compact_size_length((uint64_t)tx->outputs[i].locking_data_size)+tx->outputs[i].locking_data_size;
        if(n>BTCF_TX_MAX_SIZE || size>BTCF_TX_MAX_SIZE-n) return 0u;
        size+=n;
    }
    return size<=BTCF_TX_MAX_SIZE ? size : 0u;
}
bool btcF_transaction_is_well_formed(const btcF_transaction *tx) {
    size_t i,j; uint64_t total=0u;
    if(tx==NULL || tx->version==0u || tx->inputs==NULL || tx->outputs==NULL ||
       tx->input_count==0u || tx->output_count==0u ||
       tx->input_count>BTCF_TX_MAX_INPUTS || tx->output_count>BTCF_TX_MAX_OUTPUTS) return false;
    for(i=0u;i<tx->input_count;++i) {
        const btcF_tx_input *in=&tx->inputs[i];
        if((in->unlocking_data==NULL && in->unlocking_data_size!=0u) || in->unlocking_data_size>BTCF_TX_MAX_SCRIPT_SIZE) return false;
        for(j=0u;j<i;++j) {
            const btcF_tx_input *prior=&tx->inputs[j];
            if(in->previous_output_index==prior->previous_output_index &&
               memcmp(in->previous_txid,prior->previous_txid,BTCF_TX_HASH_SIZE)==0) return false;
        }
    }
    for(i=0u;i<tx->output_count;++i) {
        const btcF_tx_output *out=&tx->outputs[i];
        if(out->amount==0u || out->amount>BTCF_MAX_SUPPLY_UNITS ||
           (out->locking_data==NULL && out->locking_data_size!=0u) ||
           out->locking_data_size>BTCF_TX_MAX_SCRIPT_SIZE ||
           total>BTCF_MAX_SUPPLY_UNITS-out->amount) return false;
        total+=out->amount;
    }
    return btcF_transaction_serialized_size(tx)!=0u;
}
bool btcF_transaction_serialize(const btcF_transaction *tx,uint8_t *out,size_t out_size) {
    size_t need,off=0u,i;
    if(!btcF_transaction_is_well_formed(tx) || out==NULL) return false;
    need=btcF_transaction_serialized_size(tx);
    if(out_size<need) return false;
    write_u32(out+off,tx->version); off+=4u;
    off+=write_compact(out+off,(uint64_t)tx->input_count);
    for(i=0u;i<tx->input_count;++i) {
        const btcF_tx_input *in=&tx->inputs[i];
        memcpy(out+off,in->previous_txid,BTCF_TX_HASH_SIZE); off+=BTCF_TX_HASH_SIZE;
        write_u32(out+off,in->previous_output_index); off+=4u;
        off+=write_compact(out+off,(uint64_t)in->unlocking_data_size);
        if(in->unlocking_data_size!=0u) { memcpy(out+off,in->unlocking_data,in->unlocking_data_size); off+=in->unlocking_data_size; }
        write_u32(out+off,in->sequence); off+=4u;
    }
    off+=write_compact(out+off,(uint64_t)tx->output_count);
    for(i=0u;i<tx->output_count;++i) {
        const btcF_tx_output *o=&tx->outputs[i];
        write_u64(out+off,o->amount); off+=8u;
        off+=write_compact(out+off,(uint64_t)o->locking_data_size);
        if(o->locking_data_size!=0u) { memcpy(out+off,o->locking_data,o->locking_data_size); off+=o->locking_data_size; }
    }
    write_u32(out+off,tx->lock_time); off+=4u;
    return off==need;
}
bool btcF_transaction_id(const btcF_transaction *tx,uint8_t txid[BTCF_TX_HASH_SIZE]) {
    size_t n; uint8_t *bytes; uint8_t first[EVP_MAX_MD_SIZE];
    unsigned int first_n=0u,final_n=0u; EVP_MD_CTX *ctx; bool ok=false;
    if(txid==NULL || !btcF_transaction_is_well_formed(tx)) return false;
    n=btcF_transaction_serialized_size(tx); bytes=(uint8_t *)malloc(n);
    if(bytes==NULL) return false;
    if(!btcF_transaction_serialize(tx,bytes,n)) { free(bytes); return false; }
    ctx=EVP_MD_CTX_new();
    if(ctx!=NULL && EVP_DigestInit_ex(ctx,EVP_sha256(),NULL)==1 &&
       EVP_DigestUpdate(ctx,bytes,n)==1 && EVP_DigestFinal_ex(ctx,first,&first_n)==1 &&
       first_n==32u && EVP_DigestInit_ex(ctx,EVP_sha256(),NULL)==1 &&
       EVP_DigestUpdate(ctx,first,first_n)==1 && EVP_DigestFinal_ex(ctx,txid,&final_n)==1 &&
       final_n==BTCF_TX_HASH_SIZE) ok=true;
    EVP_MD_CTX_free(ctx); OPENSSL_cleanse(first,sizeof(first));
    OPENSSL_cleanse(bytes,n); free(bytes); return ok;
}
