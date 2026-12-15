#include "btcF_p2p_headers.h"

#include <string.h>

static size_t compact_size_length(uint64_t value)
{
    if (value < 253u) return 1u;
    if (value <= UINT64_C(0xffff)) return 3u;
    if (value <= UINT64_C(0xffffffff)) return 5u;
    return 9u;
}

static size_t write_compact(uint8_t *out, uint64_t value)
{
    size_t i;
    if (value < 253u) { out[0] = (uint8_t)value; return 1u; }
    if (value <= UINT64_C(0xffff)) {
        out[0] = 0xfdu; out[1] = (uint8_t)value;
        out[2] = (uint8_t)(value >> 8u); return 3u;
    }
    if (value <= UINT64_C(0xffffffff)) {
        out[0] = 0xfeu;
        for (i = 0u; i < 4u; ++i) out[1u + i] = (uint8_t)(value >> (8u * i));
        return 5u;
    }
    out[0] = 0xffu;
    for (i = 0u; i < 8u; ++i) out[1u + i] = (uint8_t)(value >> (8u * i));
    return 9u;
}

static bool read_compact(const uint8_t *data, size_t size,
                         size_t *offset, uint64_t *value)
{
    uint8_t marker;
    size_t i;
    if (*offset >= size) return false;
    marker = data[(*offset)++];
    if (marker < 253u) { *value = marker; return true; }
    if (marker == 253u) {
        if (size - *offset < 2u) return false;
        *value = (uint64_t)data[*offset] |
            ((uint64_t)data[*offset + 1u] << 8u);
        *offset += 2u;
        return *value >= 253u;
    }
    if (marker == 254u) {
        if (size - *offset < 4u) return false;
        *value = 0u;
        for (i = 0u; i < 4u; ++i)
            *value |= (uint64_t)data[*offset + i] << (8u * i);
        *offset += 4u;
        return *value > UINT64_C(0xffff);
    }
    if (size - *offset < 8u) return false;
    *value = 0u;
    for (i = 0u; i < 8u; ++i)
        *value |= (uint64_t)data[*offset + i] << (8u * i);
    *offset += 8u;
    return *value > UINT64_C(0xffffffff);
}

bool btcF_p2p_headers_encode(
    const btcF_block_header *headers, size_t header_count,
    uint8_t *output, size_t output_size, size_t *written_size)
{
    size_t count_size, required, i, offset;
    if (written_size != NULL) *written_size = 0u;
    if (headers == NULL || output == NULL || written_size == NULL ||
        header_count == 0u ||
        header_count > (BTCF_P2P_MAX_PAYLOAD_SIZE - 9u) /
                       BTCF_BLOCK_HEADER_V1_SIZE)
        return false;
    count_size = compact_size_length((uint64_t)header_count);
    required = count_size + header_count * BTCF_BLOCK_HEADER_V1_SIZE;
    if (output_size < required) return false;
    for (i = 0u; i < header_count; ++i) {
        if (!btcF_block_header_is_valid(&headers[i]) ||
            (i > 0u && !btcF_block_header_extends(&headers[i - 1u], &headers[i])))
            return false;
    }
    offset = write_compact(output, (uint64_t)header_count);
    for (i = 0u; i < header_count; ++i) {
        if (!btcF_block_header_serialize(&headers[i], output + offset,
                                         output_size - offset)) {
            memset(output, 0, required);
            return false;
        }
        offset += BTCF_BLOCK_HEADER_V1_SIZE;
    }
    *written_size = offset;
    return offset == required;
}

bool btcF_p2p_headers_extend_tip(
    const btcF_block_header *known_tip,
    const btcF_block_header *headers,
    size_t header_count)
{
    size_t i;
    if (!btcF_block_header_is_valid(known_tip) || headers == NULL ||
        header_count == 0u ||
        !btcF_block_header_extends(known_tip, &headers[0]))
        return false;
    for (i = 1u; i < header_count; ++i) {
        if (!btcF_block_header_extends(&headers[i - 1u], &headers[i]))
            return false;
    }
    return true;
}

bool btcF_p2p_headers_decode(
    const uint8_t *payload, size_t payload_size,
    btcF_block_header *headers, size_t header_capacity, size_t *header_count)
{
    uint64_t count;
    size_t offset = 0u, i;
    if (header_count != NULL) *header_count = 0u;
    if (headers == NULL || header_count == NULL) return false;
    if (header_capacity > 0u) memset(headers, 0, header_capacity * sizeof(*headers));
    if (payload == NULL || payload_size > BTCF_P2P_MAX_PAYLOAD_SIZE ||
        !read_compact(payload, payload_size, &offset, &count) || count == 0u ||
        count > header_capacity ||
        count > (uint64_t)((payload_size - offset) / BTCF_BLOCK_HEADER_V1_SIZE) ||
        payload_size - offset != (size_t)count * BTCF_BLOCK_HEADER_V1_SIZE)
        return false;
    for (i = 0u; i < (size_t)count; ++i) {
        if (!btcF_block_header_deserialize(payload + offset,
                BTCF_BLOCK_HEADER_V1_SIZE, &headers[i]) ||
            (i > 0u && !btcF_block_header_extends(&headers[i - 1u], &headers[i]))) {
            memset(headers, 0, (size_t)count * sizeof(*headers));
            return false;
        }
        offset += BTCF_BLOCK_HEADER_V1_SIZE;
    }
    *header_count = (size_t)count;
    return true;
}

bool btcF_p2p_send_headers_fd(
    int socket_fd, const uint8_t network_magic[BTCF_P2P_MAGIC_SIZE],
    const btcF_block_header *headers, size_t header_count,
    uint8_t *payload_buffer, size_t payload_buffer_size,
    uint8_t *frame_buffer, size_t frame_buffer_size)
{
    size_t payload_size = 0u;
    if (socket_fd < 0 || network_magic == NULL || payload_buffer == NULL ||
        frame_buffer == NULL || !btcF_p2p_headers_encode(headers, header_count,
            payload_buffer, payload_buffer_size, &payload_size)) return false;
    return btcF_p2p_send_frame_fd(socket_fd, network_magic, "headers",
        payload_buffer, payload_size, frame_buffer, frame_buffer_size);
}

bool btcF_p2p_receive_headers_fd(
    int socket_fd, const uint8_t network_magic[BTCF_P2P_MAGIC_SIZE],
    uint8_t *frame_buffer, size_t frame_buffer_size,
    btcF_block_header *headers, size_t header_capacity, size_t *header_count)
{
    const uint8_t *payload = NULL;
    size_t payload_size = 0u;
    char command[BTCF_P2P_COMMAND_BUFFER_SIZE] = {0};
    if (header_count != NULL) *header_count = 0u;
    if (headers != NULL && header_capacity > 0u)
        memset(headers, 0, header_capacity * sizeof(*headers));
    if (!btcF_p2p_receive_frame_fd(socket_fd, network_magic, frame_buffer,
            frame_buffer_size, command, &payload, &payload_size) ||
        strcmp(command, "headers") != 0) return false;
    return btcF_p2p_headers_decode(payload, payload_size, headers,
                                   header_capacity, header_count);
}
