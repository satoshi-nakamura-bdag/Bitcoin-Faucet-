#include "btcn_peer_discovery_v1.h"

#include <string.h>

static void put_u16(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)(v & 0xffu);
    p[1] = (uint8_t)(v >> 8u);
}

static void put_u32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v & 0xffu);
    p[1] = (uint8_t)((v >> 8u) & 0xffu);
    p[2] = (uint8_t)((v >> 16u) & 0xffu);
    p[3] = (uint8_t)(v >> 24u);
}

static uint16_t get_u16(const uint8_t *p)
{
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8u));
}

static uint32_t get_u32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8u) |
           ((uint32_t)p[2] << 16u) | ((uint32_t)p[3] << 24u);
}

static uint64_t get_u64(const uint8_t *p)
{
    uint64_t value = 0u;
    size_t i;
    for (i = 0u; i < 8u; ++i) value |= (uint64_t)p[i] << (8u * i);
    return value;
}

static void put_u64(uint8_t *p, uint64_t value)
{
    size_t i;
    for (i = 0u; i < 8u; ++i) p[i] = (uint8_t)(value >> (8u * i));
}

static bool valid_ip(const uint8_t ip[BTCN_ADDR_V1_IP_SIZE])
{
    static const uint8_t zero[BTCN_ADDR_V1_IP_SIZE] = {0};
    return memcmp(ip, zero, sizeof(zero)) != 0;
}

bool btcn_addr_v1_encode(const btcn_peer_address_v1 *peers, size_t count,
                         uint8_t *output, size_t output_capacity,
                         size_t *written)
{
    size_t i, required;
    if (output == NULL || written == NULL || count > BTCN_ADDR_V1_MAX_PEERS ||
        (count != 0u && peers == NULL)) return false;
    required = BTCN_ADDR_V1_HEADER_SIZE + count * BTCN_ADDR_V1_ENTRY_SIZE;
    if (output_capacity < required) return false;
    for (i = 0u; i < count; ++i) {
        if (peers[i].port == 0u || !valid_ip(peers[i].ip)) return false;
    }
    put_u32(output, (uint32_t)count);
    for (i = 0u; i < count; ++i) {
        uint8_t *entry = output + BTCN_ADDR_V1_HEADER_SIZE + i * BTCN_ADDR_V1_ENTRY_SIZE;
        put_u32(entry, peers[i].timestamp);
        put_u64(entry + 4u, peers[i].services);
        memcpy(entry + 12u, peers[i].ip, BTCN_ADDR_V1_IP_SIZE);
        put_u16(entry + 28u, peers[i].port);
    }
    *written = required;
    return true;
}

bool btcn_addr_v1_decode(const uint8_t *payload, size_t payload_size,
                         uint32_t now, uint32_t max_future_skew,
                         btcn_peer_address_v1 *peers, size_t capacity,
                         size_t *count)
{
    uint32_t encoded_count;
    btcn_peer_address_v1 decoded[BTCN_ADDR_V1_MAX_PEERS];
    size_t i, expected;
    if (count == NULL) return false;
    *count = 0u;
    if (payload == NULL || payload_size < BTCN_ADDR_V1_HEADER_SIZE)
        return false;
    encoded_count = get_u32(payload);
    if (encoded_count > BTCN_ADDR_V1_MAX_PEERS ||
        encoded_count > capacity || (encoded_count != 0u && peers == NULL))
        return false;
    expected = BTCN_ADDR_V1_HEADER_SIZE + (size_t)encoded_count * BTCN_ADDR_V1_ENTRY_SIZE;
    if (payload_size != expected) return false;
    for (i = 0u; i < encoded_count; ++i) {
        const uint8_t *entry = payload + BTCN_ADDR_V1_HEADER_SIZE + i * BTCN_ADDR_V1_ENTRY_SIZE;
        uint32_t timestamp = get_u32(entry);
        uint16_t port = get_u16(entry + 28u);
        if (port == 0u || !valid_ip(entry + 12u) ||
            (timestamp > now && timestamp - now > max_future_skew)) return false;
        decoded[i].timestamp = timestamp;
        decoded[i].services = get_u64(entry + 4u);
        memcpy(decoded[i].ip, entry + 12u, BTCN_ADDR_V1_IP_SIZE);
        decoded[i].port = port;
    }
    if (encoded_count != 0u)
        memcpy(peers, decoded, (size_t)encoded_count * sizeof(decoded[0]));
    *count = (size_t)encoded_count;
    return true;
}
