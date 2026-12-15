#include "btcF_p2p_handshake.h"

#include <assert.h>
#include <stdint.h>
#include <string.h>

int main(void)
{
    btcF_p2p_version_message local = {0}, remote = {0}, decoded = {0};
    uint8_t payload[BTCF_P2P_VERSION_PAYLOAD_SIZE];
    uint32_t selected = 99u;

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
    return 0;
}
