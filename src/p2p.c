#include "btcF_p2p.h"

#include <openssl/crypto.h>
#include <openssl/evp.h>

#include <string.h>
#include <errno.h>
#include <sys/socket.h>

static bool valid_command(const char *command, size_t *length)
{
    size_t i;
    if (command == NULL || length == NULL) return false;
    for (i = 0u; i < BTCF_P2P_COMMAND_SIZE; ++i) {
        unsigned char c = (unsigned char)command[i];
        if (c == '\0') {
            if (i == 0u) return false;
            *length = i;
            return true;
        }
        if (!((c >= 'a' && c <= 'z') ||
              (c >= '0' && c <= '9') || c == '_')) return false;
    }
    if (command[BTCF_P2P_COMMAND_SIZE] != '\0') return false;
    *length = BTCF_P2P_COMMAND_SIZE;
    return true;
}

static bool frame_checksum(const uint8_t *payload, size_t payload_size,
                           uint8_t checksum[4])
{
    uint8_t first[32], second[32];
    unsigned int first_size = 0u, second_size = 0u;
    EVP_MD_CTX *ctx = EVP_MD_CTX_new();
    bool ok = false;
    if (ctx != NULL &&
        EVP_DigestInit_ex(ctx, EVP_sha256(), NULL) == 1 &&
        (payload_size == 0u || EVP_DigestUpdate(ctx, payload, payload_size) == 1) &&
        EVP_DigestFinal_ex(ctx, first, &first_size) == 1 && first_size == 32u &&
        EVP_DigestInit_ex(ctx, EVP_sha256(), NULL) == 1 &&
        EVP_DigestUpdate(ctx, first, first_size) == 1 &&
        EVP_DigestFinal_ex(ctx, second, &second_size) == 1 && second_size == 32u) {
        memcpy(checksum, second, 4u);
        ok = true;
    }
    OPENSSL_cleanse(first, sizeof(first));
    OPENSSL_cleanse(second, sizeof(second));
    EVP_MD_CTX_free(ctx);
    return ok;
}

static bool valid_wire_command(const uint8_t *command)
{
    size_t i;
    bool padding_seen = false;
    size_t command_length = 0u;
    for (i = 0u; i < BTCF_P2P_COMMAND_SIZE; ++i) {
        uint8_t c = command[i];
        if (c == 0u) {
            padding_seen = true;
            continue;
        }
        if (padding_seen ||
            !((c >= 'a' && c <= 'z') ||
              (c >= '0' && c <= '9') || c == '_')) return false;
        ++command_length;
    }
    return command_length != 0u;
}

static uint32_t read_u32_le(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8u) |
           ((uint32_t)p[2] << 16u) | ((uint32_t)p[3] << 24u);
}

static void write_u32_le(uint8_t *p, uint32_t value)
{
    size_t i;
    for (i = 0u; i < 4u; ++i) {
        p[i] = (uint8_t)(value & 0xffu);
        value >>= 8u;
    }
}

bool btcF_p2p_frame_encode(const uint8_t network_magic[4],
                           const char *command,
                           const uint8_t *payload, size_t payload_size,
                           uint8_t *output, size_t output_size,
                           size_t *written_size)
{
    size_t command_size, required;
    uint8_t checksum[4];
    if (written_size != NULL) *written_size = 0u;
    if (network_magic == NULL || output == NULL || written_size == NULL ||
        (payload == NULL && payload_size != 0u) ||
        payload_size > BTCF_P2P_MAX_PAYLOAD_SIZE ||
        !valid_command(command, &command_size) ||
        payload_size > SIZE_MAX - BTCF_P2P_HEADER_SIZE) return false;
    required = BTCF_P2P_HEADER_SIZE + payload_size;
    if (output_size < required ||
        !frame_checksum(payload, payload_size, checksum)) return false;
    memcpy(output, network_magic, 4u);
    memset(output + 4u, 0, BTCF_P2P_COMMAND_SIZE);
    memcpy(output + 4u, command, command_size);
    write_u32_le(output + 16u, (uint32_t)payload_size);
    memcpy(output + 20u, checksum, 4u);
    if (payload_size != 0u)
        memcpy(output + BTCF_P2P_HEADER_SIZE, payload, payload_size);
    *written_size = required;
    OPENSSL_cleanse(checksum, sizeof(checksum));
    return true;
}

bool btcF_p2p_frame_decode(const uint8_t network_magic[4],
                           const uint8_t *frame, size_t frame_size,
                           char command[BTCF_P2P_COMMAND_BUFFER_SIZE],
                           const uint8_t **payload, size_t *payload_size)
{
    uint32_t length;
    size_t i, command_length = 0u;
    uint8_t checksum[4];
    bool padding_seen = false;
    if (payload != NULL) *payload = NULL;
    if (payload_size != NULL) *payload_size = 0u;
    if (command != NULL) command[0] = '\0';
    if (network_magic == NULL || frame == NULL || command == NULL ||
        payload == NULL || payload_size == NULL ||
        frame_size < BTCF_P2P_HEADER_SIZE ||
        CRYPTO_memcmp(frame, network_magic, 4u) != 0 ||
        !valid_wire_command(frame + 4u)) return false;
    for (i = 0u; i < BTCF_P2P_COMMAND_SIZE; ++i) {
        uint8_t c = frame[4u + i];
        if (c == 0u) {
            padding_seen = true;
            continue;
        }
        if (padding_seen ||
            !((c >= 'a' && c <= 'z') ||
              (c >= '0' && c <= '9') || c == '_')) return false;
        ++command_length;
    }
    if (command_length == 0u) return false;
    length = read_u32_le(frame + 16u);
    if (length > BTCF_P2P_MAX_PAYLOAD_SIZE ||
        (size_t)length != frame_size - BTCF_P2P_HEADER_SIZE) return false;
    if (!frame_checksum(frame + BTCF_P2P_HEADER_SIZE, length, checksum) ||
        CRYPTO_memcmp(checksum, frame + 20u, 4u) != 0) {
        OPENSSL_cleanse(checksum, sizeof(checksum));
        return false;
    }
    memcpy(command, frame + 4u, command_length);
    command[command_length] = '\0';
    *payload = frame + BTCF_P2P_HEADER_SIZE;
    *payload_size = length;
    OPENSSL_cleanse(checksum, sizeof(checksum));
    return true;
}

static bool socket_write_all(int fd, const uint8_t *data, size_t size)
{
    size_t offset = 0u;
    while (offset < size) {
#ifdef MSG_NOSIGNAL
        ssize_t sent = send(fd, data + offset, size - offset, MSG_NOSIGNAL);
#else
        ssize_t sent = send(fd, data + offset, size - offset, 0);
#endif
        if (sent < 0 && errno == EINTR) continue;
        if (sent <= 0) return false;
        offset += (size_t)sent;
    }
    return true;
}

static bool socket_read_all(int fd, uint8_t *data, size_t size)
{
    size_t offset = 0u;
    while (offset < size) {
        ssize_t received = recv(fd, data + offset, size - offset, 0);
        if (received < 0 && errno == EINTR) continue;
        if (received <= 0) return false;
        offset += (size_t)received;
    }
    return true;
}

bool btcF_p2p_send_frame_fd(
    int socket_fd, const uint8_t network_magic[4], const char *command,
    const uint8_t *payload, size_t payload_size,
    uint8_t *frame_buffer, size_t frame_buffer_size)
{
    size_t frame_size = 0u;
    if (socket_fd < 0 || frame_buffer == NULL ||
        !btcF_p2p_frame_encode(network_magic, command, payload, payload_size,
                              frame_buffer, frame_buffer_size, &frame_size))
        return false;
    return socket_write_all(socket_fd, frame_buffer, frame_size);
}

bool btcF_p2p_receive_frame_fd(
    int socket_fd, const uint8_t network_magic[4],
    uint8_t *frame_buffer, size_t frame_buffer_size,
    char command[BTCF_P2P_COMMAND_BUFFER_SIZE],
    const uint8_t **payload, size_t *payload_size)
{
    uint32_t length;
    size_t frame_size;
    if (payload != NULL) *payload = NULL;
    if (payload_size != NULL) *payload_size = 0u;
    if (command != NULL) command[0] = '\0';
    if (socket_fd < 0 || network_magic == NULL || frame_buffer == NULL ||
        command == NULL || payload == NULL || payload_size == NULL ||
        frame_buffer_size < BTCF_P2P_HEADER_SIZE) return false;
    if (!socket_read_all(socket_fd, frame_buffer, BTCF_P2P_HEADER_SIZE))
        return false;
    if (CRYPTO_memcmp(frame_buffer, network_magic, 4u) != 0 ||
        !valid_wire_command(frame_buffer + 4u)) return false;
    length = read_u32_le(frame_buffer + 16u);
    if (length > BTCF_P2P_MAX_PAYLOAD_SIZE ||
        (size_t)length > frame_buffer_size - BTCF_P2P_HEADER_SIZE)
        return false;
    frame_size = BTCF_P2P_HEADER_SIZE + (size_t)length;
    if (!socket_read_all(socket_fd, frame_buffer + BTCF_P2P_HEADER_SIZE,
                         (size_t)length)) return false;
    return btcF_p2p_frame_decode(network_magic, frame_buffer, frame_size,
                                 command, payload, payload_size);
}

static void p2p_write_u64_le(uint8_t output[8], uint64_t value)
{
    size_t i;
    for (i = 0u; i < 8u; ++i) {
        output[i] = (uint8_t)value;
        value >>= 8u;
    }
}

static uint64_t p2p_read_u64_le(const uint8_t input[8])
{
    uint64_t value = 0u;
    size_t i;
    for (i = 0u; i < 8u; ++i)
        value |= (uint64_t)input[i] << (8u * i);
    return value;
}

bool btcF_p2p_ping_fd(
    int socket_fd, const uint8_t network_magic[BTCF_P2P_MAGIC_SIZE],
    uint64_t nonce, uint8_t *frame_buffer, size_t frame_buffer_size)
{
    uint8_t payload[8];
    char command[BTCF_P2P_COMMAND_BUFFER_SIZE];
    const uint8_t *response = NULL;
    size_t response_size = 0u;
    bool ok = false;

    if (socket_fd < 0 || network_magic == NULL || frame_buffer == NULL ||
        frame_buffer_size < BTCF_P2P_HEADER_SIZE + sizeof(payload) ||
        nonce == 0u) return false;
    p2p_write_u64_le(payload, nonce);
    if (!btcF_p2p_send_frame_fd(socket_fd, network_magic, "ping",
                                payload, sizeof(payload),
                                frame_buffer, frame_buffer_size) ||
        !btcF_p2p_receive_frame_fd(socket_fd, network_magic,
                                   frame_buffer, frame_buffer_size,
                                   command, &response, &response_size))
        goto done;
    ok = strcmp(command, "pong") == 0 &&
         response_size == sizeof(payload) &&
         p2p_read_u64_le(response) == nonce;
done:
    OPENSSL_cleanse(payload, sizeof(payload));
    return ok;
}
