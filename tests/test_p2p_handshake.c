#include "btcF_p2p_handshake.h"
#include "btcF_p2p.h"

#include <assert.h>
#include <stdint.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

static bool nonce_seen(uint64_t nonce, void *context)
{
    uint64_t *stored = context;
    if (*stored == nonce) return true;
    *stored = nonce;
    return false;
}

int main(void)
{
    btcF_p2p_version_message local = {0}, remote = {0}, decoded = {0};
    uint8_t payload[BTCF_P2P_VERSION_PAYLOAD_SIZE];
    uint32_t selected = 99u;
    uint64_t stored_nonce = 0u;

    local.minimum_protocol_version = 1u;
    local.maximum_protocol_version = 4u;
    local.services = 3u;
    local.timestamp = 123456u;
    local.nonce = 7u;
    local.start_height = 88u;
    memset(local.chain_id, 0x11, sizeof(local.chain_id));
    memset(local.genesis_hash, 0x22, sizeof(local.genesis_hash));

    assert(btcF_p2p_version_encode(&local, payload, sizeof(payload)));
    assert(btcF_p2p_version_decode(payload, sizeof(payload), &decoded));
    assert(decoded.minimum_protocol_version == 1u);
    assert(decoded.maximum_protocol_version == 4u);
    assert(decoded.services == 3u && decoded.timestamp == 123456u);
    assert(decoded.nonce == 7u && decoded.start_height == 88u);
    assert(memcmp(decoded.chain_id, local.chain_id, 32u) == 0);
    assert(memcmp(decoded.genesis_hash, local.genesis_hash, 32u) == 0);

    remote = local;
    remote.minimum_protocol_version = 2u;
    remote.maximum_protocol_version = 3u;
    assert(btcF_p2p_version_negotiate(&local, &remote, &selected));
    assert(selected == 3u);
    remote = local;
    remote.minimum_protocol_version = 2u;
    remote.maximum_protocol_version = 3u;
    remote.nonce = 8u;
    remote.timestamp = local.timestamp;
    assert(btcF_p2p_version_validate_peer(
        &local, &remote, local.timestamp, 30u, nonce_seen,
        &stored_nonce, &selected));
    assert(selected == 3u && stored_nonce == 8u);
    assert(!btcF_p2p_version_validate_peer(
        &local, &remote, local.timestamp, 30u, nonce_seen,
        &stored_nonce, &selected));
    assert(selected == 0u);
    stored_nonce = 0u;
    remote.timestamp = local.timestamp + 31u;
    assert(!btcF_p2p_version_validate_peer(
        &local, &remote, local.timestamp, 30u, nonce_seen,
        &stored_nonce, &selected));
    remote.timestamp = local.timestamp;
    remote.nonce = local.nonce;
    assert(!btcF_p2p_version_validate_peer(
        &local, &remote, local.timestamp, 30u, nonce_seen,
        &stored_nonce, &selected));

    remote.minimum_protocol_version = 5u;
    remote.maximum_protocol_version = 6u;
    selected = 99u;
    assert(!btcF_p2p_version_negotiate(&local, &remote, &selected));
    assert(selected == 0u);

    remote = local;
    remote.chain_id[0] ^= 1u;
    assert(!btcF_p2p_version_negotiate(&local, &remote, &selected));
    remote = local;
    remote.genesis_hash[0] ^= 1u;
    assert(!btcF_p2p_version_negotiate(&local, &remote, &selected));

    remote = local;
    remote.nonce = 0u;
    assert(!btcF_p2p_version_encode(&remote, payload, sizeof(payload)));
    memset(payload, 0, sizeof(payload));
    assert(!btcF_p2p_version_decode(payload, sizeof(payload), &decoded));
    assert(decoded.nonce == 0u);
    assert(!btcF_p2p_version_decode(payload, sizeof(payload) - 1u, &decoded));
    assert(decoded.minimum_protocol_version == 0u);

    remote = local;
    remote.minimum_protocol_version = 0u;
    assert(!btcF_p2p_version_negotiate(&local, &remote, &selected));
    {
        int sockets[2];
        uint8_t magic[4] = {0x42u, 0x54u, 0x43u, 0x46u};
        uint8_t remote_payload[BTCF_P2P_VERSION_PAYLOAD_SIZE];
        uint8_t remote_frame[BTCF_P2P_HANDSHAKE_FRAME_BUFFER_SIZE];
        uint8_t local_frame[BTCF_P2P_HANDSHAKE_FRAME_BUFFER_SIZE];
        char command[BTCF_P2P_COMMAND_BUFFER_SIZE];
        const uint8_t *received_payload = NULL;
        size_t received_size = 0u;
        uint64_t handshake_nonce = 0u;
        uint32_t negotiated = 0u;

        remote = local;
        remote.minimum_protocol_version = 2u;
        remote.maximum_protocol_version = 3u;
        remote.nonce = 8u;
        assert(socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) == 0);
        assert(btcF_p2p_version_encode(
            &remote, remote_payload, sizeof(remote_payload)));
        assert(btcF_p2p_send_frame_fd(
            sockets[1], magic, "version", remote_payload,
            sizeof(remote_payload), remote_frame, sizeof(remote_frame)));
        assert(btcF_p2p_handshake_fd(
            sockets[0], magic, &local, local.timestamp, 0u,
            nonce_seen, &handshake_nonce, &negotiated,
            local_frame, sizeof(local_frame)));
        assert(negotiated == 3u && handshake_nonce == 8u);
        assert(btcF_p2p_receive_frame_fd(
            sockets[1], magic, local_frame, sizeof(local_frame),
            command, &received_payload, &received_size));
        assert(strcmp(command, "version") == 0);
        assert(btcF_p2p_version_decode(
            received_payload, received_size, &decoded));
        assert(decoded.nonce == local.nonce);
        (void)close(sockets[0]);
        (void)close(sockets[1]);
    }

    return 0;
}
