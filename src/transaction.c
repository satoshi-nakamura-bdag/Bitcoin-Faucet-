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

static bool read_bytes(const uint8_t *data, size_t size, size_t *offset,
                       uint8_t *output, size_t output_size)
{
    if (*offset > size || output_size > size - *offset) return false;
    if (output_size != 0u) memcpy(output, data + *offset, output_size);
    *offset += output_size;
    return true;
}

static bool read_u32(const uint8_t *data, size_t size, size_t *offset,
                     uint32_t *value)
{
    uint8_t b[4];
    if (!read_bytes(data, size, offset, b, sizeof(b))) return false;
    *value = (uint32_t)b[0] | ((uint32_t)b[1] << 8u) |
             ((uint32_t)b[2] << 16u) | ((uint32_t)b[3] << 24u);
    return true;
}

static bool read_u64(const uint8_t *data, size_t size, size_t *offset,
                     uint64_t *value)
{
    uint8_t b[8];
    size_t i;
    if (!read_bytes(data, size, offset, b, sizeof(b))) return false;
    *value = 0u;
    for (i = 0u; i < 8u; ++i) *value |= (uint64_t)b[i] << (8u * i);
    return true;
}

static bool read_compact(const uint8_t *data, size_t size, size_t *offset,
                         uint64_t *value)
{
    uint8_t marker;
    uint32_t v32;
    uint64_t v64;
    if (!read_bytes(data, size, offset, &marker, 1u)) return false;
    if (marker < 253u) { *value = marker; return true; }
    if (marker == 253u) {
        uint8_t b[2];
        if (!read_bytes(data, size, offset, b, 2u)) return false;
        *value = (uint64_t)b[0] | ((uint64_t)b[1] << 8u);
        return *value >= 253u;
    }
    if (marker == 254u) {
        if (!read_u32(data, size, offset, &v32)) return false;
        *value = v32;
        return *value > UINT64_C(0xffff);
    }
    if (!read_u64(data, size, offset, &v64)) return false;
    *value = v64;
    return *value > UINT64_C(0xffffffff);
}

bool btcF_transaction_deserialize(
    const uint8_t *data, size_t data_size,
    btcF_tx_input *inputs, size_t input_capacity,
    btcF_tx_output *outputs, size_t output_capacity,
    uint8_t *script_storage, size_t script_storage_size,
    btcF_transaction *transaction)
{
    size_t offset = 0u, script_offset = 0u, i;
    uint32_t version, lock_time;
    uint64_t count, script_size;
    btcF_transaction decoded;

    if (transaction == NULL) return false;
    memset(transaction, 0, sizeof(*transaction));
    if (data == NULL || data_size == 0u || data_size > BTCF_TX_MAX_SIZE ||
        inputs == NULL || outputs == NULL || script_storage == NULL)
        return false;
    if (!read_u32(data, data_size, &offset, &version) || version == 0u ||
        !read_compact(data, data_size, &offset, &count) ||
        count == 0u || count > BTCF_TX_MAX_INPUTS ||
        count > input_capacity) return false;
    memset(inputs, 0, (size_t)count * sizeof(*inputs));
    for (i = 0u; i < (size_t)count; ++i) {
        btcF_tx_input *in = &inputs[i];
        if (!read_bytes(data, data_size, &offset, in->previous_txid, 32u) ||
            !read_u32(data, data_size, &offset, &in->previous_output_index) ||
            !read_compact(data, data_size, &offset, &script_size) ||
            script_size > BTCF_TX_MAX_SCRIPT_SIZE ||
            script_size > script_storage_size - script_offset ||
            !read_bytes(data, data_size, &offset,
                        script_storage + script_offset, (size_t)script_size) ||
            !read_u32(data, data_size, &offset, &in->sequence)) return false;
        in->unlocking_data = script_storage + script_offset;
        in->unlocking_data_size = (size_t)script_size;
        script_offset += (size_t)script_size;
    }
    if (!read_compact(data, data_size, &offset, &count) ||
        count == 0u || count > BTCF_TX_MAX_OUTPUTS ||
        count > output_capacity) return false;
    memset(outputs, 0, (size_t)count * sizeof(*outputs));
    for (i = 0u; i < (size_t)count; ++i) {
        btcF_tx_output *out = &outputs[i];
        if (!read_u64(data, data_size, &offset, &out->amount) ||
            !read_compact(data, data_size, &offset, &script_size) ||
            script_size > BTCF_TX_MAX_SCRIPT_SIZE ||
            script_size > script_storage_size - script_offset ||
            !read_bytes(data, data_size, &offset,
                        script_storage + script_offset, (size_t)script_size))
            return false;
        out->locking_data = script_storage + script_offset;
        out->locking_data_size = (size_t)script_size;
        script_offset += (size_t)script_size;
    }
    if (!read_u32(data, data_size, &offset, &lock_time) ||
        offset != data_size) return false;
    decoded.version = version;
    decoded.inputs = inputs;
    decoded.input_count = (size_t)(data[4] < 253u ? data[4] :
                          data[4] == 253u ? (size_t)data[5] + ((size_t)data[6] << 8u) :
                          data[4] == 254u ? 0u : 0u);
    /* Count is reparsed from the serialized input section for clarity and
     * to avoid relying on a narrowed encoded count. */
    {
        size_t cursor = 4u;
        uint64_t input_count;
        if (!read_compact(data, data_size, &cursor, &input_count)) return false;
        decoded.input_count = (size_t)input_count;
    }
    decoded.outputs = outputs;
    decoded.output_count = (size_t)count;
    decoded.lock_time = lock_time;
    if (!btcF_transaction_is_well_formed(&decoded)) return false;
    *transaction = decoded;
    return true;
}
