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
#define BTCF_DEVICE_ENTITLEMENT_DOMAIN_SIZE 27u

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

/*
 * Verify a canonical, domain-separated Ed25519 entitlement signature.
 * The caller must separately enforce payment finality, revocation state,
 * epoch validity, product catalogue policy, and consensus weight caps.
 */
bool btcF_device_entitlement_verify(
    const btcF_device_entitlement *entitlement,
    const uint8_t issuer_public_key[BTCF_CRYPTO_PUBLIC_KEY_SIZE],
    const uint8_t signature[BTCF_CRYPTO_SIGNATURE_SIZE]);

#ifdef __cplusplus
}
#endif

#endif
