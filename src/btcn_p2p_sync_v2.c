#include "btcn_p2p_sync_v2.h"

#include <string.h>

static void write_u32_le(uint8_t *out, uint32_t value)
{
    out[0] = (uint8_t)value;
    out[1] = (uint8_t)(value >> 8u);
    out[2] = (uint8_t)(value >> 16u);
    out[3] = (uint8_t)(value >> 24u);
}

static uint32_t read_u32_le(const uint8_t *in)
{
    return (uint32_t)in[0] | ((uint32_t)in[1] << 8u) |
           ((uint32_t)in[2] << 16u) | ((uint32_t)in[3] << 24u);
}

static void write_u64_le(uint8_t *out, uint64_t value)
{
    size_t i;
    for (i = 0u; i < 8u; ++i)
        out[i] = (uint8_t)(value >> (8u * i));
}

static uint64_t read_u64_le(const uint8_t *in)
{
    uint64_t value = 0u;
    size_t i;
    for (i = 0u; i < 8u; ++i)
        value |= (uint64_t)in[i] << (8u * i);
    return value;
}

bool btcn_getheaders_v2_encode(
    const btcn_getheaders_v2 *request,
    uint8_t output[BTCN_P2P_GETHEADERS_V2_SIZE])
{
    if (request == NULL || output == NULL || request->max_headers == 0u ||
        request->max_headers > BTCN_P2P_MAX_HEADERS_PER_RESPONSE)
        return false;
    write_u64_le(output, request->start_height);
    write_u32_le(output + 8u, request->max_headers);
    return true;
}

bool btcn_getheaders_v2_decode(
    const uint8_t *payload, size_t payload_size,
    btcn_getheaders_v2 *request)
{
    btcn_getheaders_v2 decoded;
    if (request != NULL) memset(request, 0, sizeof(*request));
    if (payload == NULL || request == NULL ||
        payload_size != BTCN_P2P_GETHEADERS_V2_SIZE)
        return false;
    decoded.start_height = read_u64_le(payload);
    decoded.max_headers = read_u32_le(payload + 8u);
    if (decoded.max_headers == 0u ||
        decoded.max_headers > BTCN_P2P_MAX_HEADERS_PER_RESPONSE)
        return false;
    *request = decoded;
    return true;
}

bool btcn_getheaders_v2_collect(
    const btcn_getheaders_v2 *request,
    const btcn_header_store *store,
    btcF_block_header *headers,
    size_t header_capacity,
    size_t *header_count)
{
    uint64_t available;
    size_t count, index;

    if (header_count != NULL) *header_count = 0u;
    if (request == NULL || store == NULL || header_count == NULL ||
        request->max_headers == 0u ||
        request->max_headers > BTCN_P2P_MAX_HEADERS_PER_RESPONSE ||
        (header_capacity > 0u && headers == NULL))
        return false;
    if ((uint64_t)request->max_headers > (uint64_t)header_capacity)
        return false;

    if (request->start_height >= btcn_header_store_count(store))
        return true;

    available = btcn_header_store_count(store) - request->start_height;
    count = available < request->max_headers
        ? (size_t)available : (size_t)request->max_headers;
    for (index = 0u; index < count; ++index) {
        if (!btcn_header_store_get(
                store, request->start_height + (uint64_t)index,
                &headers[index])) {
            memset(headers, 0, index * sizeof(*headers));
            return false;
        }
    }
    *header_count = count;
    return true;
}
