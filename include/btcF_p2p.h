#ifndef BTCF_P2P_H
#define BTCF_P2P_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define BTCF_P2P_MAGIC_SIZE 4u
#define BTCF_P2P_COMMAND_SIZE 12u
#define BTCF_P2P_HEADER_SIZE 24u
#define BTCF_P2P_MAX_PAYLOAD_SIZE (4u * 1024u * 1024u)
#define BTCF_P2P_COMMAND_BUFFER_SIZE 13u

/* Encode/decode one complete V1 frame. Network magic is supplied by the
 * caller because BTCF Mainnet and Testnet magic values are not yet selected.
 * Decoded payload points into the caller-owned frame buffer.
 */
bool btcF_p2p_frame_encode(
    const uint8_t network_magic[BTCF_P2P_MAGIC_SIZE],
    const char *command,
    const uint8_t *payload,
    size_t payload_size,
    uint8_t *output,
    size_t output_size,
    size_t *written_size);

/* Blocking POSIX stream helpers for an already-connected socket. The caller
 * supplies frame storage; decoded payload points into that storage.
 */
bool btcF_p2p_send_frame_fd(
    int socket_fd,
    const uint8_t network_magic[BTCF_P2P_MAGIC_SIZE],
    const char *command,
    const uint8_t *payload,
    size_t payload_size,
    uint8_t *frame_buffer,
    size_t frame_buffer_size);

bool btcF_p2p_receive_frame_fd(
    int socket_fd,
    const uint8_t network_magic[BTCF_P2P_MAGIC_SIZE],
    uint8_t *frame_buffer,
    size_t frame_buffer_size,
    char command[BTCF_P2P_COMMAND_BUFFER_SIZE],
    const uint8_t **payload,
    size_t *payload_size);

/* Send an 8-byte little-endian ping nonce and require a matching pong.
 * The caller supplies a connected blocking socket and frame storage.
 */
bool btcF_p2p_ping_fd(
    int socket_fd,
    const uint8_t network_magic[BTCF_P2P_MAGIC_SIZE],
    uint64_t nonce,
    uint8_t *frame_buffer,
    size_t frame_buffer_size);

bool btcF_p2p_frame_decode(
    const uint8_t network_magic[BTCF_P2P_MAGIC_SIZE],
    const uint8_t *frame,
    size_t frame_size,
    char command[BTCF_P2P_COMMAND_BUFFER_SIZE],
    const uint8_t **payload,
    size_t *payload_size);

#ifdef __cplusplus
}
#endif

#endif
