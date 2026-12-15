#ifndef BTCF_P2P_HEADERS_H
#define BTCF_P2P_HEADERS_H

#include "btcF_block.h"
#include "btcF_p2p.h"

#ifdef __cplusplus
extern "C" {
#endif

/* A headers payload is CompactSize(count) followed by contiguous canonical
 * 116-byte V1 headers. The first header is structurally checked; each later
 * header must directly extend its predecessor. */
bool btcF_p2p_headers_encode(
    const btcF_block_header *headers, size_t header_count,
    uint8_t *output, size_t output_size, size_t *written_size);

/* Verify a decoded batch begins immediately after the caller's known tip. */
bool btcF_p2p_headers_extend_tip(
    const btcF_block_header *known_tip,
    const btcF_block_header *headers,
    size_t header_count);

bool btcF_p2p_headers_decode(
    const uint8_t *payload, size_t payload_size,
    btcF_block_header *headers, size_t header_capacity, size_t *header_count);

bool btcF_p2p_send_headers_fd(
    int socket_fd, const uint8_t network_magic[BTCF_P2P_MAGIC_SIZE],
    const btcF_block_header *headers, size_t header_count,
    uint8_t *payload_buffer, size_t payload_buffer_size,
    uint8_t *frame_buffer, size_t frame_buffer_size);

bool btcF_p2p_receive_headers_fd(
    int socket_fd, const uint8_t network_magic[BTCF_P2P_MAGIC_SIZE],
    uint8_t *frame_buffer, size_t frame_buffer_size,
    btcF_block_header *headers, size_t header_capacity, size_t *header_count);

#ifdef __cplusplus
}
#endif
#endif
