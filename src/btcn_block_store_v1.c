#define _POSIX_C_SOURCE 200809L
#include "btcn_block_store_v1.h"

#include <errno.h>
#include <fcntl.h>
#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define STORE_MAGIC "BTCNBLK1"
#define STORE_VERSION 1u
#define STORE_PREFIX_SIZE 16u
#define RECORD_PREFIX_SIZE 68u

struct btcn_block_store_v1 {
    int fd;
    uint64_t count;
    off_t end;
    btcF_block_header tip;
};

static void put_u32(uint8_t *p, uint32_t v)
{
    p[0]=(uint8_t)v; p[1]=(uint8_t)(v>>8u);
    p[2]=(uint8_t)(v>>16u); p[3]=(uint8_t)(v>>24u);
}
static uint32_t get_u32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1]<<8u) |
           ((uint32_t)p[2]<<16u) | ((uint32_t)p[3]<<24u);
}
static bool read_at(int fd, uint8_t *p, size_t n, off_t at)
{
    size_t done=0u;
    while(done<n) {
        ssize_t got=pread(fd,p+done,n-done,at+(off_t)done);
        if(got<0 && errno==EINTR) continue;
        if(got<=0) return false;
        done+=(size_t)got;
    }
    return true;
}
static bool write_all(int fd, const uint8_t *p, size_t n)
{
    size_t done=0u;
    while(done<n) {
        ssize_t put=write(fd,p+done,n-done);
        if(put<0 && errno==EINTR) continue;
        if(put<=0) return false;
        done+=(size_t)put;
    }
    return true;
}
static bool hash256(const uint8_t *data,size_t size,uint8_t out[32])
{
    uint8_t first[32];
    unsigned int n=0u;
    bool ok=false;
    EVP_MD_CTX *ctx=EVP_MD_CTX_new();
    if(ctx!=NULL &&
       EVP_DigestInit_ex(ctx,EVP_sha256(),NULL)==1 &&
       EVP_DigestUpdate(ctx,data,size)==1 &&
       EVP_DigestFinal_ex(ctx,first,&n)==1 && n==32u &&
       EVP_DigestInit_ex(ctx,EVP_sha256(),NULL)==1 &&
       EVP_DigestUpdate(ctx,first,sizeof(first))==1 &&
       EVP_DigestFinal_ex(ctx,out,&n)==1 && n==32u) ok=true;
    EVP_MD_CTX_free(ctx);
    OPENSSL_cleanse(first,sizeof(first));
    return ok;
}
static bool decode_block_header(const uint8_t *data,size_t size,
                                btcF_block_header *header,uint8_t hash[32])
{
    return data!=NULL && size>=BTCF_BLOCK_HEADER_V1_SIZE &&
        btcF_block_header_deserialize(data,BTCF_BLOCK_HEADER_V1_SIZE,header) &&
        btcF_block_header_hash(header,hash);
}
static bool record_read(int fd,off_t at,uint32_t *size,uint8_t hash[32],
                         uint8_t checksum[32],uint8_t **payload)
{
    uint8_t prefix[RECORD_PREFIX_SIZE];
    uint8_t actual[32];
    uint8_t *bytes;
    if(!read_at(fd,prefix,sizeof(prefix),at)) return false;
    *size=get_u32(prefix);
    if(*size<BTCF_BLOCK_V1_PREFIX_SIZE ||
       *size>BTCN_BLOCK_STORE_V1_MAX_BLOCK_SIZE) return false;
    memcpy(hash,prefix+4u,32u);
    memcpy(checksum,prefix+36u,32u);
    bytes=malloc(*size);
    if(bytes==NULL) return false;
    if(!read_at(fd,bytes,*size,at+(off_t)sizeof(prefix)) ||
       !hash256(bytes,*size,actual) ||
       CRYPTO_memcmp(actual,checksum,32u)!=0) {
        free(bytes); OPENSSL_cleanse(actual,sizeof(actual)); return false;
    }
    OPENSSL_cleanse(actual,sizeof(actual));
    *payload=bytes;
    return true;
}
static bool validate_record(const uint8_t *payload,uint32_t size,
                            const uint8_t expected_hash[32],
                            const btcF_block_header *previous,
                            btcF_block_header *decoded)
{
    uint8_t actual_hash[32];
    bool ok=decode_block_header(payload,size,decoded,actual_hash) &&
        CRYPTO_memcmp(actual_hash,expected_hash,32u)==0 &&
        btcF_block_header_extends(previous,decoded);
    OPENSSL_cleanse(actual_hash,sizeof(actual_hash));
    return ok;
}
btcn_block_store_v1 *btcn_block_store_v1_open(
    const char *path,const btcF_block_header *genesis)
{
    btcn_block_store_v1 *store=NULL;
    struct stat st;
    uint8_t prefix[STORE_PREFIX_SIZE];
    btcF_block_header previous;
    off_t at, end;
    int fd;
    bool created=false;
    if(path==NULL || path[0]=='\0' || genesis==NULL ||
       genesis->height!=0u || !btcF_block_header_is_valid(genesis)) return NULL;
    fd=open(path,O_RDWR|O_CREAT|O_EXCL|O_NOFOLLOW,S_IRUSR|S_IWUSR);
    if(fd>=0) created=true;
    else if(errno==EEXIST) fd=open(path,O_RDWR|O_NOFOLLOW);
    if(fd<0) return NULL;
    if(created) {
        memset(prefix,0,sizeof(prefix));
        memcpy(prefix,STORE_MAGIC,8u);
        put_u32(prefix+8u,STORE_VERSION);
        put_u32(prefix+12u,BTCF_BLOCK_HEADER_V1_SIZE);
        if(!write_all(fd,prefix,sizeof(prefix)) || fsync(fd)!=0) {
            close(fd); unlink(path); return NULL;
        }
    }
    if(fstat(fd,&st)!=0 || !S_ISREG(st.st_mode) ||
       st.st_size<(off_t)STORE_PREFIX_SIZE ||
       !read_at(fd,prefix,sizeof(prefix),0) ||
       memcmp(prefix,STORE_MAGIC,8u)!=0 ||
       get_u32(prefix+8u)!=STORE_VERSION ||
       get_u32(prefix+12u)!=BTCF_BLOCK_HEADER_V1_SIZE) {
        close(fd); return NULL;
    }
    previous=*genesis;
    at=(off_t)STORE_PREFIX_SIZE;
    end=st.st_size;
    while(at<end) {
        uint32_t size=0u;
        uint8_t hash[32],checksum[32],*payload=NULL;
        btcF_block_header decoded;
        if(end-at<(off_t)RECORD_PREFIX_SIZE ||
           !record_read(fd,at,&size,hash,checksum,&payload) ||
           (uint64_t)(end-at)<(uint64_t)RECORD_PREFIX_SIZE+(uint64_t)size ||
           !validate_record(payload,size,hash,&previous,&decoded)) {
            free(payload); close(fd); return NULL;
        }
        free(payload);
        previous=decoded;
        at+=(off_t)RECORD_PREFIX_SIZE+(off_t)size;
        if(store==NULL) {
            store=calloc(1u,sizeof(*store));
            if(store==NULL) { close(fd); return NULL; }
            store->fd=fd;
        }
        if(store->count==UINT64_MAX) { btcn_block_store_v1_close(store); return NULL; }
        ++store->count;
    }
    if(at!=end) { if(store) btcn_block_store_v1_close(store); else close(fd); return NULL; }
    if(store==NULL) {
        store=calloc(1u,sizeof(*store));
        if(store==NULL) { close(fd); return NULL; }
        store->fd=fd;
    }
    store->end=end;
    store->tip=previous;
    return store;
}
void btcn_block_store_v1_close(btcn_block_store_v1 *store)
{
    if(store==NULL) return;
    if(store->fd>=0) close(store->fd);
    OPENSSL_cleanse(store,sizeof(*store));
    free(store);
}
bool btcn_block_store_v1_append(btcn_block_store_v1 *store,
    const uint8_t *data,size_t size,uint8_t out_hash[32])
{
    btcF_block_header header;
    uint8_t hash[32],checksum[32],prefix[RECORD_PREFIX_SIZE];
    off_t original_end;
    if(store==NULL || store->fd<0 || data==NULL || out_hash==NULL ||
       size<BTCF_BLOCK_V1_PREFIX_SIZE || size>BTCN_BLOCK_STORE_V1_MAX_BLOCK_SIZE ||
       size>UINT32_MAX || !decode_block_header(data,size,&header,hash) ||
       !btcF_block_header_extends(&store->tip,&header) ||
       !hash256(data,size,checksum)) return false;
    memset(prefix,0,sizeof(prefix));
    put_u32(prefix,(uint32_t)size);
    memcpy(prefix+4u,hash,32u);
    memcpy(prefix+36u,checksum,32u);
    original_end=store->end;
    if(lseek(store->fd,original_end,SEEK_SET)!=original_end ||
       !write_all(store->fd,prefix,sizeof(prefix)) ||
       !write_all(store->fd,data,size) || fsync(store->fd)!=0) {
        {
            int rollback_status = ftruncate(store->fd, original_end);
            if (rollback_status == 0) rollback_status = fsync(store->fd);
            (void)rollback_status;
        }
        OPENSSL_cleanse(hash,sizeof(hash));
        OPENSSL_cleanse(checksum,sizeof(checksum));
        return false;
    }
    store->end+=(off_t)sizeof(prefix)+(off_t)size;
    store->tip=header;
    ++store->count;
    memcpy(out_hash,hash,32u);
    OPENSSL_cleanse(hash,sizeof(hash));
    OPENSSL_cleanse(checksum,sizeof(checksum));
    return true;
}
bool btcn_block_store_v1_read(const btcn_block_store_v1 *store,
    const uint8_t wanted[32],uint8_t *output,size_t capacity,size_t *written)
{
    off_t at;
    if(written!=NULL) *written=0u;
    if(store==NULL || wanted==NULL || output==NULL || written==NULL) return false;
    at=(off_t)STORE_PREFIX_SIZE;
    while(at<store->end) {
        uint32_t size=0u;
        uint8_t hash[32],checksum[32],*payload=NULL;
        bool ok=record_read(store->fd,at,&size,hash,checksum,&payload);
        if(!ok) return false;
        if(CRYPTO_memcmp(hash,wanted,32u)==0) {
            if(size>capacity) { free(payload); return false; }
            memcpy(output,payload,size);
            *written=size;
            free(payload);
            return true;
        }
        free(payload);
        at+=(off_t)RECORD_PREFIX_SIZE+(off_t)size;
    }
    return false;
}
uint64_t btcn_block_store_v1_count(const btcn_block_store_v1 *store)
{
    return store==NULL?0u:store->count;
}
bool btcn_block_store_v1_get_tip(const btcn_block_store_v1 *store,
                                 btcF_block_header *header)
{
    if(store==NULL || header==NULL) return false;
    *header=store->tip;
    return true;
}
