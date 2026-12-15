#ifndef BTCN_PEER_DISCOVERY_V1_H
#define BTCN_PEER_DISCOVERY_V1_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define BTCN_ADDR_V1_MAX_PEERS 256u
#define BTCN_ADDR_V1_IP_SIZE 16u
#define BTCN_ADDR_V1_ENTRY_SIZE 30u
#define BTCN_ADDR_V1_HEADER_SIZE 4u
#define BTCN_ADDR_V1_MAX_PAYLOAD (BTCN_ADDR_V1_HEADER_SIZE + BTCN_ADDR_V1_MAX_PEERS * BTCN_ADDR_V1_ENTRY_SIZE)

typedef struct {
    uint32_t timestamp;
    uint64_t services;
    uint8_t ip[BTCN_ADDR_V1_IP_SIZE];
    uint16_t port;
} btcn_peer_address_v1;

/* Canonical little-endian bounded addr payload codec. This codec does not
 * establish peer identity, reachability, trust, or consensus authority.
 */
bool btcn_addr_v1_encode(const btcn_peer_address_v1 *peers, size_t count,
                         uint8_t *output, size_t output_capacity,
                         size_t *written);
bool btcn_addr_v1_decode(const uint8_t *payload, size_t payload_size,
                         uint32_t now, uint32_t max_future_skew,
                         btcn_peer_address_v1 *peers, size_t capacity,
                         size_t *count);

#ifdef __cplusplus
}
#endif
#endif
