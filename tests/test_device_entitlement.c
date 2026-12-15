#include "btcF_device_entitlement.h"

#include "btcF_device.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void put_u32(uint8_t *out, uint32_t value)
{
    out[0] = (uint8_t)value;
    out[1] = (uint8_t)(value >> 8u);
    out[2] = (uint8_t)(value >> 16u);
    out[3] = (uint8_t)(value >> 24u);
}

static void put_u64(uint8_t *out, uint64_t value)
{
    size_t i;
    for (i = 0u; i < 8u; ++i) {
        out[i] = (uint8_t)(value >> (i * 8u));
    }
}

static bool revocation_result(
    const uint8_t entitlement_id[BTCF_DEVICE_ENTITLEMENT_ID_SIZE],
    uint64_t revocation_version,
    void *context)
{
    (void)entitlement_id;
    (void)revocation_version;
    return *(const bool *)context;
}

int main(void)
{
    static const uint8_t seed[32] = {
        0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,
        0x09,0x0a,0x0b,0x0c,0x0d,0x0e,0x0f,0x10,
        0x11,0x12,0x13,0x14,0x15,0x16,0x17,0x18,
        0x19,0x1a,0x1b,0x1c,0x1d,0x1e,0x1f,0x20
    };
    btcF_device_entitlement entitlement;
    uint8_t public_key[32];
    uint8_t wrong_public_key[32];
    uint8_t wrong_seed[32] = {0xA5};
    uint8_t signature[64];
    uint8_t wrong_chain[32];
    bool revoked = false;
    uint8_t message[BTCF_DEVICE_ENTITLEMENT_DOMAIN_SIZE + 32u * 5u +
                    8u * 3u + 4u];
    size_t offset = 0u;
    size_t i;

    memset(&entitlement, 0, sizeof(entitlement));
    for (i = 0u; i < 32u; ++i) {
        entitlement.chain_id[i] = (uint8_t)(i + 1u);
        entitlement.entitlement_id[i] = (uint8_t)(i + 2u);
        entitlement.participant_id[i] = (uint8_t)(i + 3u);
        entitlement.product_id[i] = (uint8_t)(i + 4u);
        entitlement.payment_reference[i] = (uint8_t)(i + 5u);
    }
    entitlement.activation_epoch = 10u;
    entitlement.expiry_epoch = 20u;
    entitlement.revocation_version = 3u;
    entitlement.multiplier_bps = 15000u;

    assert(btcF_ed25519_public_key(seed, public_key));
    assert(btcF_ed25519_public_key(wrong_seed, wrong_public_key));

    memcpy(message + offset, BTCF_DEVICE_ENTITLEMENT_DOMAIN,
           BTCF_DEVICE_ENTITLEMENT_DOMAIN_SIZE);
    offset += BTCF_DEVICE_ENTITLEMENT_DOMAIN_SIZE;
    memcpy(message + offset, entitlement.chain_id, 32u); offset += 32u;
    memcpy(message + offset, entitlement.entitlement_id, 32u); offset += 32u;
    memcpy(message + offset, entitlement.participant_id, 32u); offset += 32u;
    memcpy(message + offset, entitlement.product_id, 32u); offset += 32u;
    memcpy(message + offset, entitlement.payment_reference, 32u); offset += 32u;
    put_u64(message + offset, entitlement.activation_epoch); offset += 8u;
    put_u64(message + offset, entitlement.expiry_epoch); offset += 8u;
    put_u64(message + offset, entitlement.revocation_version); offset += 8u;
    put_u32(message + offset, entitlement.multiplier_bps); offset += 4u;
    assert(offset == sizeof(message));

    assert(btcF_ed25519_sign(seed, message, sizeof(message), signature));
    assert(btcF_device_entitlement_verify(&entitlement, public_key, signature));
    assert(!btcF_device_entitlement_verify(
        &entitlement, wrong_public_key, signature));
    entitlement.chain_id[0] ^= 1u;
    assert(!btcF_device_entitlement_verify(&entitlement, public_key, signature));
    entitlement.chain_id[0] ^= 1u;
    entitlement.product_id[0] ^= 1u;
    assert(!btcF_device_entitlement_verify(&entitlement, public_key, signature));
    entitlement.product_id[0] ^= 1u;
    entitlement.payment_reference[0] ^= 1u;
    assert(!btcF_device_entitlement_verify(&entitlement, public_key, signature));
    entitlement.payment_reference[0] ^= 1u;
    entitlement.activation_epoch++;
    assert(!btcF_device_entitlement_verify(&entitlement, public_key, signature));
    entitlement.activation_epoch--;
    entitlement.expiry_epoch++;
    assert(!btcF_device_entitlement_verify(&entitlement, public_key, signature));
    entitlement.expiry_epoch--;
    entitlement.revocation_version++;
    assert(!btcF_device_entitlement_verify(&entitlement, public_key, signature));
    entitlement.revocation_version--;
    assert(btcF_device_entitlement_verify_active(
        &entitlement, public_key, signature, entitlement.chain_id, 15u,
        20000u, revocation_result, &revoked));
    assert(!btcF_device_entitlement_verify_active(
        &entitlement, public_key, signature, entitlement.chain_id, 9u,
        20000u, revocation_result, &revoked));
    assert(!btcF_device_entitlement_verify_active(
        &entitlement, public_key, signature, entitlement.chain_id, 20u,
        20000u, revocation_result, &revoked));
    memset(wrong_chain, 0xA5, sizeof(wrong_chain));
    assert(!btcF_device_entitlement_verify_active(
        &entitlement, public_key, signature, wrong_chain, 15u,
        20000u, revocation_result, &revoked));
    assert(!btcF_device_entitlement_verify_active(
        &entitlement, public_key, signature, entitlement.chain_id, 15u,
        14999u, revocation_result, &revoked));
    revoked = true;
    assert(!btcF_device_entitlement_verify_active(
        &entitlement, public_key, signature, entitlement.chain_id, 15u,
        20000u, revocation_result, &revoked));
    revoked = false;

    entitlement.multiplier_bps = 20000u;
    assert(!btcF_device_entitlement_verify(&entitlement, public_key, signature));
    entitlement.multiplier_bps = 15000u;
    entitlement.expiry_epoch = entitlement.activation_epoch;
    assert(!btcF_device_entitlement_verify(&entitlement, public_key, signature));
    entitlement.expiry_epoch = 20u;
    signature[0] ^= 1u;
    assert(!btcF_device_entitlement_verify(&entitlement, public_key, signature));
    assert(!btcF_device_entitlement_verify(NULL, public_key, signature));
    assert(!btcF_device_entitlement_verify_active(
        &entitlement, public_key, signature, entitlement.chain_id, 15u,
        20000u, NULL, NULL));

    puts("BTCF signed device entitlement tests passed.");
    return 0;
}
