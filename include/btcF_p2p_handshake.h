#ifndef BTCF_P2P_HANDSHAKE_H
#define BTCF_P2P_HANDSHAKE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define BTCF_P2P_VERSION_PAYLOAD_SIZE 104u
#define BTCF_P2P_CHAIN_HASH_SIZE 32u

typedef struct {
    uint32_t minimum_protocol_version;
    uint32_t maximum_protocol_version;
    uint64_t services;
    uint64_t timestamp;
    uint64_t nonce;
    uint64_t start_height;
    uint8_t chain_id[BTCF_P2P_CHAIN_HASH_SIZE];
    uint8_t genesis_hash[BTCF_P2P_CHAIN_HASH_SIZE];
} btcF_p2p_version_message;

bool btcF_p2p_version_encode(
    const btcF_p2p_version_message *message,
    uint8_t *output,
    size_t output_size);

bool btcF_p2p_version_decode(
    const uint8_t *payload,
    size_t payload_size,
    btcF_p2p_version_message *message);

/* Select the highest common version after requiring identical chain and
 * genesis identities. Returns false when the peers are incompatible.
 */
bool btcF_p2p_version_negotiate(
    const btcF_p2p_version_message *local,
    const btcF_p2p_version_message *remote,
    uint32_t *selected_version);

#ifdef __cplusplus
}
#endif

#endif
