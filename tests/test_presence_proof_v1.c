#include "../src/presence_proof_v1.h"
#include <openssl/crypto.h>
#include <stdio.h>

int main(void)
{
    uint8_t sk[BTCF_PQ_PRIVATE_KEY_DER_MAX], pk[BTCF_PQ_PUBLIC_KEY_DER_MAX];
    uint8_t sig[BTCF_PQ_SIGNATURE_MAX];
    size_t skn=0, pkn=0, sn=0;
    uint8_t chain[32]={1}, device[32]={2}, address[32]={3};
    const char domain[]="BTCN-PRESENCE-PROOF-V1";
    uint8_t msg[sizeof(domain)-1+104]={0};
    size_t off=sizeof(domain)-1;
    memcpy(msg,domain,off);
    memcpy(msg+off,chain,32);
    msg[off+39]=7;
    memcpy(msg+off+40,device,32);
    memcpy(msg+off+72,address,32);
    if (!btcF_pq_ml_dsa_65_available()) {
        fputs("ML-DSA-65 provider required\n",stderr);
        return 1;
    }
    bool ok=btcF_pq_ml_dsa_65_generate(sk,sizeof(sk),&skn,pk,sizeof(pk),&pkn)
        && btcF_pq_ml_dsa_65_sign(sk,skn,msg,sizeof(msg),sig,sizeof(sig),&sn);
    OPENSSL_cleanse(sk,sizeof(sk));
    if (!ok) return 2;
    if (!btcn_presence_proof_verify(chain,7,device,address,pk,pkn,sig,sn)) return 3;
    if (btcn_presence_proof_verify(chain,8,device,address,pk,pkn,sig,sn)) return 4;
    address[0]^=1;
    if (btcn_presence_proof_verify(chain,7,device,address,pk,pkn,sig,sn)) return 5;
    address[0]^=1;
    sig[0]^=1;
    if (btcn_presence_proof_verify(chain,7,device,address,pk,pkn,sig,sn)) return 6;
    return 0;
}
