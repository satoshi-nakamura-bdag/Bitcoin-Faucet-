#include "btcF_p2p_handshake.h"
#include "btcF_p2p.h"

#include <string.h>
#include <openssl/crypto.h>

static bool nonzero(const uint8_t *bytes, size_t size)
{
    size_t i;
    uint8_t aggregate = 0u;
    for (i = 0u; i < size; ++i) aggregate |= bytes[i];
    return aggregate != 0u;
}

static bool valid(const btcF_p2p_version_message *message)
{
    return message != NULL &&
        message->minimum_protocol_version != 0u &&
        message->maximum_protocol_version >= message->minimum_protocol_version &&
        message->nonce != 0u &&
        nonzero(message->chain_id, sizeof(message->chain_id)) &&
        nonzero(message->genesis_hash, sizeof(message->genesis_hash));
}

static void put_u32(uint8_t *out, uint32_t value)
{
    size_t i;
    for (i = 0u; i < 4u; ++i) {
        out[i] = (uint8_t)value;
        value >>= 8u;
    }
}

static void put_u64(uint8_t *out, uint64_t value)
{
    size_t i;
    for (i = 0u; i < 8u; ++i) {
        out[i] = (uint8_t)value;
        value >>= 8u;
    }
}

static uint32_t get_u32(const uint8_t *in)
{
    return (uint32_t)in[0] | ((uint32_t)in[1] << 8u) |
           ((uint32_t)in[2] << 16u) | ((uint32_t)in[3] << 24u);
}

static uint64_t get_u64(const uint8_t *in)
{
    uint64_t value = 0u;
    size_t i;
    for (i = 0u; i < 8u; ++i) value |= (uint64_t)in[i] << (8u * i);
    return value;
}

bool btcF_p2p_version_encode(
    const btcF_p2p_version_message *message,
    uint8_t *output,
    size_t output_size)
{
    size_t offset = 0u;
    if (!valid(message) || output == NULL ||
        output_size < BTCF_P2P_VERSION_PAYLOAD_SIZE) return false;

    put_u32(output + offset, message->minimum_protocol_version); offset += 4u;
    put_u32(output + offset, message->maximum_protocol_version); offset += 4u;
    put_u64(output + offset, message->services); offset += 8u;
    put_u64(output + offset, message->timestamp); offset += 8u;
    put_u64(output + offset, message->nonce); offset += 8u;
    put_u64(output + offset, message->start_height); offset += 8u;
    memcpy(output + offset, message->chain_id, 32u); offset += 32u;
    memcpy(output + offset, message->genesis_hash, 32u); offset += 32u;
    return offset == BTCF_P2P_VERSION_PAYLOAD_SIZE;
}

bool btcF_p2p_version_decode(
    const uint8_t *payload,
    size_t payload_size,
    btcF_p2p_version_message *message)
{
    size_t offset = 0u;
    btcF_p2p_version_message decoded;
    if (message == NULL) return false;
    memset(message, 0, sizeof(*message));
    if (payload == NULL || payload_size != BTCF_P2P_VERSION_PAYLOAD_SIZE)
        return false;

    decoded.minimum_protocol_version = get_u32(payload + offset); offset += 4u;
    decoded.maximum_protocol_version = get_u32(payload + offset); offset += 4u;
    decoded.services = get_u64(payload + offset); offset += 8u;
    decoded.timestamp = get_u64(payload + offset); offset += 8u;
    decoded.nonce = get_u64(payload + offset); offset += 8u;
    decoded.start_height = get_u64(payload + offset); offset += 8u;
    memcpy(decoded.chain_id, payload + offset, 32u); offset += 32u;
    memcpy(decoded.genesis_hash, payload + offset, 32u); offset += 32u;

    if (offset != BTCF_P2P_VERSION_PAYLOAD_SIZE || !valid(&decoded))
        return false;
    *message = decoded;
    return true;
}

bool btcF_p2p_version_negotiate(
    const btcF_p2p_version_message *local,
    const btcF_p2p_version_message *remote,
    uint32_t *selected_version)
{
    uint32_t minimum, maximum;
    if (selected_version != NULL) *selected_version = 0u;
    if (!valid(local) || !valid(remote) || selected_version == NULL ||
        memcmp(local->chain_id, remote->chain_id, 32u) != 0 ||
        memcmp(local->genesis_hash, remote->genesis_hash, 32u) != 0)
        return false;
    minimum = local->minimum_protocol_version > remote->minimum_protocol_version
        ? local->minimum_protocol_version : remote->minimum_protocol_version;
    maximum = local->maximum_protocol_version < remote->maximum_protocol_version
        ? local->maximum_protocol_version : remote->maximum_protocol_version;
    if (minimum > maximum) return false;
    *selected_version = maximum;
    return true;
}

bool btcF_p2p_version_validate_peer(
    const btcF_p2p_version_message *local,
    const btcF_p2p_version_message *remote,
    uint64_t now_timestamp,
    uint64_t maximum_clock_skew_seconds,
    btcF_p2p_nonce_seen_callback nonce_seen,
    void *nonce_context,
    uint32_t *selected_version)
{
    uint64_t difference;
    if (selected_version != NULL) *selected_version = 0u;
    if (!valid(local) || !valid(remote) || nonce_seen == NULL ||
        selected_version == NULL || local->nonce == remote->nonce) {
        return false;
    }
    difference = remote->timestamp > now_timestamp
        ? remote->timestamp - now_timestamp
        : now_timestamp - remote->timestamp;
    if (difference > maximum_clock_skew_seconds ||
        !btcF_p2p_version_negotiate(local, remote, selected_version)) {
        return false;
    }
    if (nonce_seen(remote->nonce, nonce_context)) {
        *selected_version = 0u;
        return false;
    }
    return true;
}

bool btcF_p2p_handshake_fd(
    int socket_fd,
    const uint8_t network_magic[4],
    const btcF_p2p_version_message *local,
    uint64_t now_timestamp,
    uint64_t maximum_clock_skew_seconds,
    btcF_p2p_nonce_seen_callback nonce_seen,
    void *nonce_context,
    uint32_t *selected_version,
    uint8_t *frame_buffer,
    size_t frame_buffer_size)
{
    uint8_t version_payload[BTCF_P2P_VERSION_PAYLOAD_SIZE];
    char command[BTCF_P2P_COMMAND_BUFFER_SIZE];
    const uint8_t *remote_payload = NULL;
    size_t remote_payload_size = 0u;
    btcF_p2p_version_message remote;
    bool ok = false;

    if (selected_version != NULL) *selected_version = 0u;
    if (socket_fd < 0 || network_magic == NULL || !valid(local) ||
        nonce_seen == NULL || selected_version == NULL ||
        frame_buffer == NULL ||
        frame_buffer_size < BTCF_P2P_HANDSHAKE_FRAME_BUFFER_SIZE ||
        !btcF_p2p_version_encode(local, version_payload,
                                 sizeof(version_payload)))
        return false;

    if (!btcF_p2p_send_frame_fd(
            socket_fd, network_magic, "version", version_payload,
            sizeof(version_payload), frame_buffer, frame_buffer_size) ||
        !btcF_p2p_receive_frame_fd(
            socket_fd, network_magic, frame_buffer, frame_buffer_size,
            command, &remote_payload, &remote_payload_size) ||
        strcmp(command, "version") != 0 ||
        !btcF_p2p_version_decode(remote_payload, remote_payload_size, &remote))
        goto done;

    ok = btcF_p2p_version_validate_peer(
        local, &remote, now_timestamp, maximum_clock_skew_seconds,
        nonce_seen, nonce_context, selected_version);

done:
    OPENSSL_cleanse(version_payload, sizeof(version_payload));
    OPENSSL_cleanse(&remote, sizeof(remote));
    if (!ok) *selected_version = 0u;
    return ok;
}
