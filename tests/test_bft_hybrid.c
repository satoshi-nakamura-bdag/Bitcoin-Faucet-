#include "btcF_bft_hybrid.h"
#include "btcF_crypto.h"
#include "btcF_post_quantum.h"
#include <assert.h>
#include <openssl/crypto.h>
#include <stdio.h>
#include <string.h>
int main(void) {
    uint8_t seed[2][32]={{0}},edpub[2][32],pqpriv[2][8192],pqpub[2][4096];
    size_t pqpriv_n[2]={0u,0u},pqpub_n[2]={0u,0u};
    uint8_t pqsig[2][4096],wire[2][BTCF_BFT_HYBRID_MAX_VOTE_SIZE];
    size_t wire_n[2]={0u,0u};btcF_bft_hybrid_vote votes[2],decoded[2];
    btcF_bft_hybrid_validator vals[2];size_t i;
    if(!btcF_pq_ml_dsa_65_available()){puts("ML-DSA-65 unavailable; test skipped.");return 0;}
    memset(votes,0,sizeof(votes));memset(decoded,0,sizeof(decoded));memset(vals,0,sizeof(vals));
    for(i=0u;i<2u;++i){
        memset(seed[i],(int)(0x21u+i),32u);assert(btcF_ed25519_public_key(seed[i],edpub[i]));
        assert(btcF_pq_ml_dsa_65_generate(pqpriv[i],sizeof(pqpriv[i]),&pqpriv_n[i],
                                         pqpub[i],sizeof(pqpub[i]),&pqpub_n[i]));
        memset(votes[i].chain_id,0x11,32u);votes[i].height=7u;votes[i].round=2u;
        votes[i].step=BTCF_BFT_HYBRID_PRECOMMIT;memset(votes[i].block_id,0x33,32u);
        memset(votes[i].validator_id,(int)(0x41u+i),32u);memcpy(votes[i].ed25519_public_key,edpub[i],32u);
        votes[i].ml_dsa_public_key_der=pqpub[i];votes[i].ml_dsa_public_key_der_size=pqpub_n[i];
        assert(btcF_bft_hybrid_vote_sign(&votes[i],seed[i],pqpriv[i],pqpriv_n[i],pqsig[i],sizeof(pqsig[i])));
        assert(btcF_bft_hybrid_vote_verify(&votes[i]));
        assert(btcF_bft_hybrid_vote_encode(&votes[i],wire[i],sizeof(wire[i]),&wire_n[i]));
        assert(btcF_bft_hybrid_vote_decode(wire[i],wire_n[i],&decoded[i]));
        memcpy(vals[i].validator_id,votes[i].validator_id,32u);memcpy(vals[i].ed25519_public_key,edpub[i],32u);
        vals[i].ml_dsa_public_key_der=pqpub[i];vals[i].ml_dsa_public_key_der_size=pqpub_n[i];
    }
    assert(btcF_bft_hybrid_certificate_verify(decoded,2u,vals,2u,2u));
    assert(!btcF_bft_hybrid_certificate_verify(decoded,2u,vals,2u,3u));
    {
        const uint8_t nil_steps[2] = {
            BTCF_BFT_HYBRID_PREVOTE, BTCF_BFT_HYBRID_PRECOMMIT
        };
        size_t step_index;
        for (step_index = 0u; step_index < 2u; ++step_index) {
            for (i = 0u; i < 2u; ++i) {
                memset(votes[i].block_id, 0, sizeof(votes[i].block_id));
                votes[i].step = nil_steps[step_index];
                assert(btcF_bft_hybrid_vote_sign(
                    &votes[i], seed[i], pqpriv[i], pqpriv_n[i],
                    pqsig[i], sizeof(pqsig[i])));
                assert(btcF_bft_hybrid_vote_encode(
                    &votes[i], wire[i], sizeof(wire[i]), &wire_n[i]));
                assert(btcF_bft_hybrid_vote_decode(
                    wire[i], wire_n[i], &decoded[i]));
            }
            assert(btcF_bft_hybrid_certificate_verify(
                decoded, 2u, vals, 2u, 2u));
        }
    }
    {btcF_bft_hybrid_vote dup[2]={decoded[0],decoded[0]};
     assert(!btcF_bft_hybrid_certificate_verify(dup,2u,vals,2u,2u));}
    {uint8_t save=wire[0][wire_n[0]-1u];wire[0][wire_n[0]-1u]^=1u;
     assert(!btcF_bft_hybrid_vote_decode(wire[0],wire_n[0],&decoded[0]));wire[0][wire_n[0]-1u]=save;}
    {uint8_t saved[32];memcpy(saved,decoded[1].block_id,32u);memset(decoded[1].block_id,0x55,32u);
     assert(!btcF_bft_hybrid_vote_verify(&decoded[1]));memcpy(decoded[1].block_id,saved,32u);}
    for(i=0u;i<2u;++i){OPENSSL_cleanse(seed[i],32u);OPENSSL_cleanse(pqpriv[i],sizeof(pqpriv[i]));
        OPENSSL_cleanse(pqsig[i],sizeof(pqsig[i]));OPENSSL_cleanse(wire[i],sizeof(wire[i]));}
    puts("BTCFBFT2 hybrid vote and certificate tests passed.");return 0;
}
