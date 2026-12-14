#include "btcF_eligibility.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static bool accept_nonempty_proof(const btcF_eligibility_claim *claim,
                                  void *context)
{
    unsigned int *calls = (unsigned int *)context;
    ++(*calls);
    return claim->proof_size == 3u &&
           memcmp(claim->proof, "ok!", 3u) == 0;
}

int main(void)
{
    btcF_eligibility_registry *registry = btcF_eligibility_registry_create();
    btcF_eligibility_claim claim;
    uint8_t proof[3] = {'o', 'k', '!'};
    unsigned int verifier_calls = 0u;

    assert(registry != NULL);
    memset(&claim, 0, sizeof(claim));
    memset(claim.chain_id, 0x11, sizeof(claim.chain_id));
    memset(claim.participant_id, 0x22, sizeof(claim.participant_id));
    memset(claim.nonce, 0x33, sizeof(claim.nonce));
    claim.epoch = 7u;
    claim.proof = proof;
    claim.proof_size = sizeof(proof);

    assert(btcF_eligibility_verify_and_record(
        registry, &claim, accept_nonempty_proof, &verifier_calls));
    assert(verifier_calls == 1u);
    assert(btcF_eligibility_registry_count(registry) == 1u);

    /* A second claim for the same participant in the same epoch is rejected,
     * even when it carries a different nonce.
     */
    memset(claim.nonce, 0x44, sizeof(claim.nonce));
    assert(!btcF_eligibility_verify_and_record(
        registry, &claim, accept_nonempty_proof, &verifier_calls));
    assert(verifier_calls == 1u);

    claim.epoch = 8u;
    assert(btcF_eligibility_verify_and_record(
        registry, &claim, accept_nonempty_proof, &verifier_calls));
    assert(btcF_eligibility_registry_count(registry) == 2u);

    claim.epoch = 9u;
    proof[0] = 'n';
    assert(!btcF_eligibility_verify_and_record(
        registry, &claim, accept_nonempty_proof, &verifier_calls));
    assert(btcF_eligibility_registry_count(registry) == 2u);

    claim.proof_size = BTCF_ELIGIBILITY_MAX_PROOF_SIZE + 1u;
    assert(!btcF_eligibility_verify_and_record(
        registry, &claim, accept_nonempty_proof, &verifier_calls));

    btcF_eligibility_registry_destroy(registry);
    puts("BTCF eligibility registry tests passed.");
    return 0;
}
