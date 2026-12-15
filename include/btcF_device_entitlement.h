#ifndef BTCF_DEVICE_ENTITLEMENT_H
#define BTCF_DEVICE_ENTITLEMENT_H

#include "btcF_crypto.h"

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define BTCF_DEVICE_ENTITLEMENT_ID_SIZE 32u
#define BTCF_DEVICE_PRODUCT_ID_SIZE 32u
#define BTCF_DEVICE_PAYMENT_REF_SIZE 32u
#define BTCF_DEVICE_ENTITLEMENT_DOMAIN "BTCF-DEVICE-ENTITLEMENT-V1"
#define BTCF_DEVICE_ENTITLEMENT_DOMAIN_SIZE 26u

typedef struct {
    uint8_t chain_id[32];
    uint8_t entitlement_id[BTCF_DEVICE_ENTITLEMENT_ID_SIZE];
    uint8_t participant_id[32];
    uint8_t product_id[BTCF_DEVICE_PRODUCT_ID_SIZE];
    uint8_t payment_reference[BTCF_DEVICE_PAYMENT_REF_SIZE];
    uint64_t activation_epoch;
    uint64_t expiry_epoch;
    uint64_t revocation_version;
    uint32_t multiplier_bps;
} btcF_device_entitlement;

typedef bool (*btcF_device_entitlement_revocation_check)(
    const uint8_t entitlement_id[BTCF_DEVICE_ENTITLEMENT_ID_SIZE],
    uint64_t revocation_version,
    void *context);

/*
 * Verify signature and runtime policy against a trusted chain ID, current
 * epoch, configured multiplier ceiling, and caller-supplied revocation state.
 * issuer_public_key must come from the node's trusted, versioned key set.
 * Payment finality and product authorization remain external consensus checks.
 */
bool btcF_device_entitlement_verify_active(
    const btcF_device_entitlement *entitlement,
    const uint8_t issuer_public_key[BTCF_CRYPTO_PUBLIC_KEY_SIZE],
    const uint8_t signature[BTCF_CRYPTO_SIGNATURE_SIZE],
    const uint8_t expected_chain_id[32],
    uint64_t current_epoch,
    uint32_t maximum_multiplier_bps,
    btcF_device_entitlement_revocation_check is_revoked,
    void *revocation_context);

bool btcF_device_entitlement_verify(
    const btcF_device_entitlement *entitlement,
    const uint8_t issuer_public_key[BTCF_CRYPTO_PUBLIC_KEY_SIZE],
    const uint8_t signature[BTCF_CRYPTO_SIGNATURE_SIZE]);

#ifdef __cplusplus
}
#endif

#endif
