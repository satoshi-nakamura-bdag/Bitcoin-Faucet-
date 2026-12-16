#include "btcn_pon_event_v1.h"
#include "btcF_crypto.h"

#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <string.h>

static const uint8_t domain[] = "BTCN-PON-EVENT-V1";

static bool nonzero(const uint8_t *p, size_t n)
{
    uint8_t v = 0u;
    size_t i;
    for (i = 0u; i < n; ++i) v |= p[i];
    return v != 0u;
}

static void put_u64(uint8_t *p, uint64_t v)
{
    size_t i;
    for (i = 0u; i < 8u; ++i) { p[i] = (uint8_t)v; v >>= 8u; }
}

static uint64_t get_u64(const uint8_t *p)
{
    uint64_t v = 0u;
    size_t i;
    for (i = 0u; i < 8u; ++i) v |= (uint64_t)p[i] << (8u * i);
    return v;
}

static bool participant_id(const uint8_t public_key[32], uint8_t out[32])
{
    EVP_MD_CTX *ctx = EVP_MD_CTX_new();
    unsigned int n = 0u;
    bool ok = ctx != NULL &&
        EVP_DigestInit_ex(ctx, EVP_sha256(), NULL) == 1 &&
        EVP_DigestUpdate(ctx, public_key, 32u) == 1 &&
        EVP_DigestFinal_ex(ctx, out, &n) == 1 && n == 32u;
    EVP_MD_CTX_free(ctx);
    return ok;
}

static bool message(const btcn_pon_event_v1 *e, uint8_t out[201])
{
    size_t o = 0u;
    if (e == NULL || out == NULL ||
        !nonzero(e->chain_id, 32u) || !nonzero(e->participant_id, 32u) ||
        !nonzero(e->event_id, 32u) || !nonzero(e->nonce, 32u) ||
        !nonzero(e->evidence_hash, 32u) || !nonzero(e->public_key, 32u) ||
        (e->role != 1u && e->role != 2u)) return false;
    memcpy(out + o, domain, sizeof(domain) - 1u); o += sizeof(domain) - 1u;
    memcpy(out + o, e->chain_id, 32u); o += 32u;
    memcpy(out + o, e->participant_id, 32u); o += 32u;
    memcpy(out + o, e->event_id, 32u); o += 32u;
    memcpy(out + o, e->nonce, 32u); o += 32u;
    put_u64(out + o, e->epoch); o += 8u;
    out[o++] = e->role;
    memcpy(out + o, e->evidence_hash, 32u); o += 32u;
    return o == 201u;
}

bool btcn_pon_event_v1_sign(btcn_pon_event_v1 *e, const uint8_t seed[32])
{
    uint8_t derived[32], msg[201];
    bool ok = false;
    if (e == NULL || seed == NULL) return false;
    memset(e->signature, 0, sizeof(e->signature));
    if (!btcF_ed25519_public_key(seed, derived) ||
        !participant_id(derived, e->participant_id)) goto done;
    memcpy(e->public_key, derived, 32u);
    if (!message(e, msg)) goto done;
    ok = btcF_ed25519_sign(seed, msg, sizeof(msg), e->signature);
done:
    OPENSSL_cleanse(derived, sizeof(derived));
    OPENSSL_cleanse(msg, sizeof(msg));
    return ok;
}

bool btcn_pon_event_v1_verify(const btcn_pon_event_v1 *e,
                              const uint8_t chain[32],
                              uint64_t min_epoch, uint64_t max_epoch)
{
    uint8_t msg[201], id[32];
    bool ok = false;
    if (e == NULL || chain == NULL || min_epoch > max_epoch ||
        e->epoch < min_epoch || e->epoch > max_epoch ||
        CRYPTO_memcmp(e->chain_id, chain, 32u) != 0 ||
        !participant_id(e->public_key, id) ||
        CRYPTO_memcmp(id, e->participant_id, 32u) != 0 ||
        !message(e, msg)) goto done;
    ok = btcF_ed25519_verify(e->public_key, msg, sizeof(msg), e->signature);
done:
    OPENSSL_cleanse(msg, sizeof(msg));
    OPENSSL_cleanse(id, sizeof(id));
    return ok;
}

bool btcn_pon_event_v1_encode(const btcn_pon_event_v1 *e, uint8_t out[265])
{
    uint8_t msg[201];
    if (e == NULL || out == NULL || !message(e, msg)) return false;
    memcpy(out, e->chain_id, 32u);
    memcpy(out + 32u, e->participant_id, 32u);
    memcpy(out + 64u, e->event_id, 32u);
    memcpy(out + 96u, e->nonce, 32u);
    put_u64(out + 128u, e->epoch);
    out[136] = e->role;
    memcpy(out + 137u, e->evidence_hash, 32u);
    memcpy(out + 169u, e->public_key, 32u);
    memcpy(out + 201u, e->signature, 64u);
    OPENSSL_cleanse(msg, sizeof(msg));
    return true;
}

bool btcn_pon_event_v1_decode(const uint8_t *in, size_t n,
                              const uint8_t chain[32], uint64_t min_epoch,
                              uint64_t max_epoch, btcn_pon_event_v1 *e)
{
    btcn_pon_event_v1 tmp;
    if (e == NULL) return false;
    memset(e, 0, sizeof(*e));
    if (in == NULL || n != BTCN_PON_EVENT_WIRE_SIZE) return false;
    memset(&tmp, 0, sizeof(tmp));
    memcpy(tmp.chain_id, in, 32u);
    memcpy(tmp.participant_id, in + 32u, 32u);
    memcpy(tmp.event_id, in + 64u, 32u);
    memcpy(tmp.nonce, in + 96u, 32u);
    tmp.epoch = get_u64(in + 128u);
    tmp.role = in[136];
    memcpy(tmp.evidence_hash, in + 137u, 32u);
    memcpy(tmp.public_key, in + 169u, 32u);
    memcpy(tmp.signature, in + 201u, 64u);
    if (!btcn_pon_event_v1_verify(&tmp, chain, min_epoch, max_epoch)) {
        OPENSSL_cleanse(&tmp, sizeof(tmp));
        return false;
    }
    *e = tmp;
    OPENSSL_cleanse(&tmp, sizeof(tmp));
    return true;
}
