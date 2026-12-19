#ifndef BTCN_ADDRESS_V1_H
#define BTCN_ADDRESS_V1_H
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#define BTCN_ADDRESS_SIZE 65
static inline uint32_t btcn_address_step(uint32_t c, unsigned v) {
    const uint32_t g[5]={0x3b6a57b2,0x26508e6d,0x1ea119fa,0x3d4233dd,0x2a1462b3};
    uint32_t top=c>>25;
    c=((c&0x1ffffff)<<5)^v;
    for(unsigned i=0;i<5;i++) if((top>>i)&1) c^=g[i];
    return c;
}
static inline bool btcn_address_encode(const uint8_t id[32], char out[BTCN_ADDRESS_SIZE]) {
    const char alphabet[]="qpzry9x8gf2tvdw0s3jn54khce6mua7l";
    const char hrp[]="btcn";
    if(!id||!out) return false;
    uint32_t c=1,acc=0; unsigned bits=0; size_t n=5;
    memcpy(out,"btcn1",5);
    for(unsigned i=0;i<4;i++) c=btcn_address_step(c,(unsigned)hrp[i]>>5);
    c=btcn_address_step(c,0);
    for(unsigned i=0;i<4;i++) c=btcn_address_step(c,(unsigned)hrp[i]&31);
    c=btcn_address_step(c,1); out[n++]=alphabet[1];
    for(unsigned i=0;i<32;i++){
        acc=(acc<<8)|id[i]; bits+=8;
        while(bits>=5){bits-=5; unsigned v=(acc>>bits)&31; out[n++]=alphabet[v]; c=btcn_address_step(c,v);}
    }
    if(bits){unsigned v=(acc<<(5-bits))&31; out[n++]=alphabet[v]; c=btcn_address_step(c,v);}
    for(unsigned i=0;i<6;i++) c=btcn_address_step(c,0);
    c^=0x2bc830a3;
    for(unsigned i=0;i<6;i++) out[n++]=alphabet[(c>>(5*(5-i)))&31];
    out[n]=0; return true;
}
static inline bool btcn_address_decode(const char *s,uint8_t id[32]){
    const char alphabet[]="qpzry9x8gf2tvdw0s3jn54khce6mua7l";
    uint8_t tmp[32]; char canonical[BTCN_ADDRESS_SIZE];
    if(!s||!id||strlen(s)!=64||memcmp(s,"btcn1p",6)) return false;
    uint32_t acc=0; unsigned bits=0; size_t n=0;
    for(size_t i=6;i<58;i++){
        const char *p=strchr(alphabet,s[i]); if(!p) return false;
        acc=(acc<<5)|(uint32_t)(p-alphabet); bits+=5;
        if(bits>=8){bits-=8; if(n>=32)return false; tmp[n++]=(uint8_t)(acc>>bits);}
    }
    if(n!=32||!btcn_address_encode(tmp,canonical)||strcmp(s,canonical)) return false;
    memcpy(id,tmp,32); return true;
}
#endif
