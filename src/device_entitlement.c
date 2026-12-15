#include "btcF_device_entitlement.h"

#include "btcF_device.h"

#include <stddef.h>
#include <string.h>

#define BTCF_DEVICE_ENTITLEMENT_MESSAGE_SIZE \
    (BTCF_DEVICE_ENTITLEMENT_DOMAIN_SIZE + 32u + 32u + 32u + 32u + 32u + \
     8u + 8u + 8u + 4u)

static bool bytes_nonzero(const uint8_t *bytes, size_t size)
{
    size_t index;
    uint8_t aggregate = 0u;

    for (index = 0u; index < size; ++index) {
        aggregate |= bytes[index];
    }
    return aggregate != 0u;
}

static void write_u32_le(uint8_t output[4], uint32_t value)
{
    output[0] = (uint8_t)value;
    output[1] = (uint8_t)(value >> 8u);
    output[2] = (uint8_t)(value >> 16u);
    output[3] = (uint8_t)(value >> 24u);
}

static void write_u64_le(uint8_t output[8], uint64_t value)
{
    size_t index;
    for (index = 0u; index < 8u; ++index) {
        output[index] = (uint8_t)(value >> (index * 8u));
    }
}

bool btcF_device_entitlement_verify(
    const btcF_device_entitlement *entitlement,
    const uint8_t issuer_public_key[BTCF_CRYPTO_PUBLIC_KEY_SIZE],
    const uint8_t signature[BTCF_CRYPTO_SIGNATURE_SIZE])
{
    uint8_t message[BTCF_DEVICE_ENTITLEMENT_MESSAGE_SIZE];
    size_t offset = 0u;
    bool valid;

    if (entitlement == NULL || issuer_public_key == NULL ||
        signature == NULL ||
        !bytes_nonzero(entitlement->chain_id, sizeof(entitlement->chain_id)) ||
        !bytes_nonzero(entitlement->entitlement_id,
                       sizeof(entitlement->entitlement_id)) ||
        !bytes_nonzero(entitlement->participant_id,
                       sizeof(entitlement->participant_id)) ||
        !bytes_nonzero(entitlement->product_id,
                       sizeof(entitlement->product_id)) ||
        !bytes_nonzero(entitlement->payment_reference,
                       sizeof(entitlement->payment_reference)) ||
        !bytes_nonzero(issuer_public_key, BTCF_CRYPTO_PUBLIC_KEY_SIZE) ||
        entitlement->expiry_epoch <= entitlement->activation_epoch ||
        entitlement->multiplier_bps < BTCF_DEVICE_MULTIPLIER_BASE_BPS ||
        entitlement->multiplier_bps > BTCF_DEVICE_MULTIPLIER_MAX_BPS) {
        return false;
    }

    memcpy(message + offset, BTCF_DEVICE_ENTITLEMENT_DOMAIN,
           BTCF_DEVICE_ENTITLEMENT_DOMAIN_SIZE);
    offset += BTCF_DEVICE_ENTITLEMENT_DOMAIN_SIZE;
    memcpy(message + offset, entitlement->chain_id, 32u);
    offset += 32u;
    memcpy(message + offset, entitlement->entitlement_id, 32u);
    offset += 32u;
    memcpy(message + offset, entitlement->participant_id, 32u);
    offset += 32u;
    memcpy(message + offset, entitlement->product_id, 32u);
    offset += 32u;
    memcpy(message + offset, entitlement->payment_reference, 32u);
    offset += 32u;
    write_u64_le(message + offset, entitlement->activation_epoch);
    offset += 8u;
    write_u64_le(message + offset, entitlement->expiry_epoch);
    offset += 8u;
    write_u64_le(message + offset, entitlement->revocation_version);
    offset += 8u;
    write_u32_le(message + offset, entitlement->multiplier_bps);
    offset += 4u;

    valid = offset == sizeof(message) &&
            btcF_ed25519_verify(issuer_public_key, message, sizeof(message),
                                signature);
    memset(message, 0, sizeof(message));
    return valid;
}

bool btcF_device_entitlement_verify_active(
    const btcF_device_entitlement *entitlement,
    const uint8_t issuer_public_key[BTCF_CRYPTO_PUBLIC_KEY_SIZE],
    const uint8_t signature[BTCF_CRYPTO_SIGNATURE_SIZE],
    const uint8_t expected_chain_id[32],
    uint64_t current_epoch,
    uint32_t maximum_multiplier_bps,
    btcF_device_entitlement_revocation_check is_revoked,
    void *revocation_context)
{
    if (entitlement == NULL || expected_chain_id == NULL ||
        is_revoked == NULL ||
        memcmp(entitlement->chain_id, expected_chain_id, 32u) != 0 ||
        current_epoch < entitlement->activation_epoch ||
        current_epoch >= entitlement->expiry_epoch ||
        maximum_multiplier_bps < BTCF_DEVICE_MULTIPLIER_BASE_BPS ||
        maximum_multiplier_bps > BTCF_DEVICE_MULTIPLIER_MAX_BPS ||
        entitlement->multiplier_bps > maximum_multiplier_bps ||
        !btcF_device_entitlement_verify(entitlement, issuer_public_key,
                                        signature) ||
        is_revoked(entitlement->entitlement_id,
                   entitlement->revocation_version,
                   revocation_context)) {
        return false;
    }
    return true;
}
