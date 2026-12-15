#include "btcn_participation_event_v2.h"

#include <openssl/evp.h>

#include <stddef.h>
#include <string.h>

static bool bytes_are_nonzero(const uint8_t *bytes, size_t size)
{
    uint8_t aggregate = 0u;
    size_t i;
    for (i = 0u; i < size; ++i) aggregate |= bytes[i];
    return aggregate != 0u;
}

static void write_u64_le(uint8_t output[8], uint64_t value)
{
    size_t i;
    for (i = 0u; i < 8u; ++i) {
        output[i] = (uint8_t)(value & UINT64_C(0xff));
        value >>= 8u;
    }
}

bool btcn_participation_event_v2_commitment(
    const btcn_participation_event_v2 *event,
    uint8_t commitment[BTCN_PARTICIPATION_EVENT_COMMITMENT_SIZE])
{
    static const uint8_t domain[] = "BTCN-PARTICIPATION-EVENT-V2";
    uint8_t epoch_le[8];
    uint8_t role;
    unsigned int digest_size = 0u;
    EVP_MD_CTX *context;
    bool ok = false;

    if (event == NULL || commitment == NULL ||
        !bytes_are_nonzero(event->chain_id, sizeof(event->chain_id)) ||
        !bytes_are_nonzero(event->subject_id, sizeof(event->subject_id)) ||
        !bytes_are_nonzero(event->event_id, sizeof(event->event_id)) ||
        !bytes_are_nonzero(event->nonce, sizeof(event->nonce)) ||
        (event->role != BTCN_PARTICIPATION_ROLE_PARTICIPANT &&
         event->role != BTCN_PARTICIPATION_ROLE_NETWORK_NODE)) {
        return false;
    }

    write_u64_le(epoch_le, event->epoch);
    role = (uint8_t)event->role;
    context = EVP_MD_CTX_new();
    if (context == NULL) return false;

    if (EVP_DigestInit_ex(context, EVP_sha256(), NULL) == 1 &&
        EVP_DigestUpdate(context, domain, sizeof(domain) - 1u) == 1 &&
        EVP_DigestUpdate(context, event->chain_id, sizeof(event->chain_id)) == 1 &&
        EVP_DigestUpdate(context, event->subject_id, sizeof(event->subject_id)) == 1 &&
        EVP_DigestUpdate(context, event->event_id, sizeof(event->event_id)) == 1 &&
        EVP_DigestUpdate(context, event->nonce, sizeof(event->nonce)) == 1 &&
        EVP_DigestUpdate(context, epoch_le, sizeof(epoch_le)) == 1 &&
        EVP_DigestUpdate(context, &role, sizeof(role)) == 1 &&
        EVP_DigestFinal_ex(context, commitment, &digest_size) == 1 &&
        digest_size == BTCN_PARTICIPATION_EVENT_COMMITMENT_SIZE) {
        ok = true;
    }

    EVP_MD_CTX_free(context);
    return ok;
}
