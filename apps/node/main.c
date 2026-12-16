#define _POSIX_C_SOURCE 200809L
#include "btcF_p2p.h"
#include "btcF_p2p_handshake.h"
#include "btcF_p2p_headers.h"
#include "btcn_p2p_sync_v2.h"
#include "btcn_header_store.h"
#include "btcn_protocol_identity_v2.h"
#include "btcn_testnet_v1.h"
#include "btcn_peer_discovery_v1.h"
#include "btcn_peer_book_v1.h"
#include "btcn_block_store_v1.h"
#include "btcF_block_v1.h"

#include <openssl/rand.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <openssl/ssl.h>
#include <netdb.h>
#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>

#define BTCN_NODE_FRAME_SIZE (BTCF_P2P_HEADER_SIZE + BTCF_P2P_MAX_PAYLOAD_SIZE)
#define BTCN_NODE_NONCE_CACHE_SIZE 1024u
#define BTCN_NODE_MAX_INBOUND_PEERS 64u
#define BTCN_NODE_MAX_TOTAL_PEER_SOCKETS 80u

static volatile sig_atomic_t running = 1;
static volatile sig_atomic_t stop_requested = 0;
static int node_listener_fd = -1;
static uint64_t nonce_cache[BTCN_NODE_NONCE_CACHE_SIZE];
static size_t nonce_cache_count;
static size_t nonce_cache_next;
static pthread_mutex_t nonce_mutex = PTHREAD_MUTEX_INITIALIZER;
static SSL_CTX *rpc_ssl_context;
static char rpc_bearer_token[129];
static btcn_header_store *header_store;
static btcn_block_store_v1 *block_store;
static btcn_peer_book_v1 peer_book;
static pthread_mutex_t peer_book_mutex = PTHREAD_MUTEX_INITIALIZER;
static char peer_book_path[1024] = "btcn-testnet-peerbook.dat";
static pthread_mutex_t block_store_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t header_store_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t inbound_peer_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t peer_worker_condition = PTHREAD_COND_INITIALIZER;
static size_t inbound_peer_workers;
static size_t reconnect_peer_workers;
static int active_peer_sockets[BTCN_NODE_MAX_TOTAL_PEER_SOCKETS];
static size_t active_peer_socket_count;
static pthread_mutex_t active_peer_socket_mutex = PTHREAD_MUTEX_INITIALIZER;

static int register_peer_socket(int peer_fd)
{
    int registered = 0;
    (void)pthread_mutex_lock(&active_peer_socket_mutex);
    if (active_peer_socket_count < BTCN_NODE_MAX_TOTAL_PEER_SOCKETS) {
        active_peer_sockets[active_peer_socket_count++] = peer_fd;
        registered = 1;
    }
    (void)pthread_mutex_unlock(&active_peer_socket_mutex);
    return registered;
}

static void unregister_peer_socket(int peer_fd)
{
    size_t i;
    (void)pthread_mutex_lock(&active_peer_socket_mutex);
    for (i = 0u; i < active_peer_socket_count; ++i) {
        if (active_peer_sockets[i] == peer_fd) {
            --active_peer_socket_count;
            active_peer_sockets[i] = active_peer_sockets[active_peer_socket_count];
            break;
        }
    }
    (void)pthread_mutex_unlock(&active_peer_socket_mutex);
}

static void shutdown_active_peer_sockets(void)
{
    size_t i;
    (void)pthread_mutex_lock(&active_peer_socket_mutex);
    for (i = 0u; i < active_peer_socket_count; ++i)
        (void)shutdown(active_peer_sockets[i], SHUT_RDWR);
    (void)pthread_mutex_unlock(&active_peer_socket_mutex);
}

static void stop_node(int signal_number)
{
    (void)signal_number;
    stop_requested = 1;
    running = 0;
    if (node_listener_fd >= 0) (void)shutdown(node_listener_fd, SHUT_RDWR);
}

void btcn_node_prepare_start(void)
{
    stop_requested = 0;
    running = 1;
}

void btcn_node_request_stop(void)
{
    stop_node(0);
}

static int hex_nibble(char value)
{
    if (value >= '0' && value <= '9') return value - '0';
    if (value >= 'a' && value <= 'f') return value - 'a' + 10;
    if (value >= 'A' && value <= 'F') return value - 'A' + 10;
    return -1;
}

static int decode_hex(const char *text, uint8_t *output, size_t output_size)
{
    size_t i;
    if (text == NULL || output == NULL || strlen(text) != output_size * 2u)
        return 0;
    for (i = 0u; i < output_size; ++i) {
        int high = hex_nibble(text[i * 2u]);
        int low = hex_nibble(text[i * 2u + 1u]);
        if (high < 0 || low < 0) return 0;
        output[i] = (uint8_t)(((unsigned int)high << 4u) | (unsigned int)low);
    }
    return 1;
}

static int parse_port(const char *text, char output[6])
{
    char *end = NULL;
    long value;
    if (text == NULL || text[0] == '\0') return 0;
    value = strtol(text, &end, 10);
    if (end == text || *end != '\0' || value < 1 || value > 65535)
        return 0;
    (void)snprintf(output, 6u, "%ld", value);
    return 1;
}

static bool nonce_seen(uint64_t nonce, void *context)
{
    size_t i;
    bool seen = false;
    (void)context;
    (void)pthread_mutex_lock(&nonce_mutex);
    for (i = 0u; i < nonce_cache_count; ++i) {
        if (nonce_cache[i] == nonce) { seen = true; break; }
    }
    if (!seen) {
        nonce_cache[nonce_cache_next] = nonce;
        nonce_cache_next = (nonce_cache_next + 1u) % BTCN_NODE_NONCE_CACHE_SIZE;
        if (nonce_cache_count < BTCN_NODE_NONCE_CACHE_SIZE) ++nonce_cache_count;
    }
    (void)pthread_mutex_unlock(&nonce_mutex);
    return seen;
}

static int create_loopback_listener(const char *port)
{
    struct sockaddr_in address;
    int listener, enabled = 1;
    char service[6];
    if (!parse_port(port, service)) return -1;
    listener = socket(AF_INET, SOCK_STREAM, 0);
    if (listener < 0) return -1;
    (void)setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &enabled, sizeof(enabled));
    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_port = htons((uint16_t)atoi(service));
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (bind(listener, (struct sockaddr *)&address, sizeof(address)) != 0 || listen(listener, 16) != 0) {
        (void)close(listener);
        return -1;
    }
    return listener;
}

static int create_listener(const char *port)
{
    struct addrinfo hints, *addresses = NULL, *entry;
    int listener = -1, enabled = 1;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;
    if (getaddrinfo(NULL, port, &hints, &addresses) != 0) return -1;
    for (entry = addresses; entry != NULL; entry = entry->ai_next) {
        listener = socket(entry->ai_family, entry->ai_socktype, entry->ai_protocol);
        if (listener < 0) continue;
        (void)setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &enabled, sizeof(enabled));
        if (bind(listener, entry->ai_addr, entry->ai_addrlen) == 0 &&
            listen(listener, 32) == 0) break;
        (void)close(listener);
        listener = -1;
    }
    freeaddrinfo(addresses);
    return listener;
}


static int request_next_block(int peer_fd, const uint8_t network_magic[4],
                              uint8_t *frame, size_t frame_size)
{
    btcF_block_header wanted;
    uint8_t hash[32];
    uint64_t next_height;
    int available = 0;
    (void)pthread_mutex_lock(&block_store_mutex);
    next_height = btcn_block_store_v1_count(block_store) + 1u;
    (void)pthread_mutex_unlock(&block_store_mutex);
    (void)pthread_mutex_lock(&header_store_mutex);
    if (next_height < btcn_header_store_count(header_store) &&
        btcn_header_store_get(header_store, next_height, &wanted) &&
        btcF_block_header_hash(&wanted, hash)) available = 1;
    (void)pthread_mutex_unlock(&header_store_mutex);
    return !available || btcF_p2p_send_frame_fd(
        peer_fd, network_magic, "getblock", hash, sizeof(hash), frame, frame_size);
}

static int send_stored_block(int peer_fd, const uint8_t network_magic[4],
                             const uint8_t wanted_hash[32],
                             uint8_t *frame, size_t frame_size)
{
    uint8_t *bytes = malloc(BTCN_BLOCK_STORE_V1_MAX_BLOCK_SIZE);
    size_t size = 0u;
    int found;
    if (bytes == NULL) return 0;
    (void)pthread_mutex_lock(&block_store_mutex);
    found = btcn_block_store_v1_read(block_store, wanted_hash, bytes,
        BTCN_BLOCK_STORE_V1_MAX_BLOCK_SIZE, &size);
    (void)pthread_mutex_unlock(&block_store_mutex);
    if (found && size > 0u)
        found = btcF_p2p_send_frame_fd(peer_fd, network_magic, "block",
                                       bytes, size, frame, frame_size);
    free(bytes);
    return found;
}

static int accept_block_payload(const uint8_t *payload, size_t payload_size)
{
    const size_t capacity = 100000u;
    btcF_transaction *transactions = calloc(BTCF_BLOCK_V1_MAX_TRANSACTIONS,
                                             sizeof(*transactions));
    btcF_tx_input *inputs = calloc(capacity, sizeof(*inputs));
    btcF_tx_output *outputs = calloc(capacity, sizeof(*outputs));
    uint8_t *scripts = malloc(BTCF_BLOCK_V1_MAX_SIZE);
    btcF_block_v1 block;
    btcF_block_header expected, tip;
    uint8_t expected_hash[32], actual_hash[32];
    int ok = 0;
    memset(&block, 0, sizeof(block));
    if (transactions == NULL || inputs == NULL || outputs == NULL || scripts == NULL)
        goto done;
    if (!btcF_block_v1_deserialize(payload, payload_size, transactions,
            BTCF_BLOCK_V1_MAX_TRANSACTIONS, inputs, capacity, outputs, capacity,
            scripts, BTCF_BLOCK_V1_MAX_SIZE, &block)) goto done;
    (void)pthread_mutex_lock(&header_store_mutex);
    ok = btcn_header_store_get(header_store, block.header.height, &expected) &&
         btcF_block_header_hash(&expected, expected_hash) &&
         btcF_block_header_hash(&block.header, actual_hash) &&
         memcmp(expected_hash, actual_hash, 32u) == 0;
    (void)pthread_mutex_unlock(&header_store_mutex);
    if (!ok) goto done;
    (void)pthread_mutex_lock(&block_store_mutex);
    ok = btcn_block_store_v1_get_tip(block_store, &tip) &&
         btcF_block_header_extends(&tip, &block.header) &&
         btcn_block_store_v1_append(block_store, payload, payload_size, actual_hash);
    (void)pthread_mutex_unlock(&block_store_mutex);
done:
    free(transactions);
    free(inputs);
    free(outputs);
    free(scripts);
    return ok;
}

static int start_reconnect_peer(const char *target,
    const uint8_t network_magic[4],
    const btcF_p2p_version_message *local);

static void handle_peer(
    int peer_fd,
    const uint8_t network_magic[4],
    const btcF_p2p_version_message *local)
{
    uint8_t *frame = NULL;
    char command[BTCF_P2P_COMMAND_BUFFER_SIZE];
    const uint8_t *payload = NULL;
    size_t payload_size = 0u;
    uint32_t negotiated = 0u;
    struct timeval timeout;
    bool ready = false;
    bool socket_registered = false;
    btcF_p2p_version_message session_local = *local;

    if (!running || !register_peer_socket(peer_fd)) {
        (void)close(peer_fd);
        return;
    }
    socket_registered = true;
    if (!running) {
        unregister_peer_socket(peer_fd);
        (void)close(peer_fd);
        return;
    }
    session_local.timestamp = (uint64_t)time(NULL);
    if (RAND_bytes((unsigned char *)&session_local.nonce, sizeof(session_local.nonce)) != 1 ||
        session_local.nonce == 0u) goto done;
    timeout.tv_sec = 60;
    timeout.tv_usec = 0;
    (void)setsockopt(peer_fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
    (void)setsockopt(peer_fd, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));
    frame = (uint8_t *)malloc(BTCN_NODE_FRAME_SIZE);
    if (frame == NULL) goto done;

    if (!btcF_p2p_handshake_fd(
            peer_fd, network_magic, &session_local, session_local.timestamp, 300u,
            nonce_seen, NULL, &negotiated, frame, BTCN_NODE_FRAME_SIZE))
        goto done;

    if (!btcF_p2p_send_frame_fd(peer_fd, network_magic, "verack", NULL, 0u,
                                frame, BTCN_NODE_FRAME_SIZE) ||
        !btcF_p2p_receive_frame_fd(peer_fd, network_magic, frame,
                                   BTCN_NODE_FRAME_SIZE, command,
                                   &payload, &payload_size) ||
        strcmp(command, "verack") != 0 || payload_size != 0u)
        goto done;

    ready = true;
    (void)printf("BTCN peer handshake complete; protocol=%u\n", negotiated);
    (void)fflush(stdout);

    if (!btcF_p2p_send_frame_fd(peer_fd, network_magic, "getaddr",
                                NULL, 0u, frame, BTCN_NODE_FRAME_SIZE))
        goto done;

    {
        btcn_getheaders_v2 request;
        uint8_t request_payload[BTCN_P2P_GETHEADERS_V2_SIZE];
        (void)pthread_mutex_lock(&header_store_mutex);
        request.start_height = btcn_header_store_count(header_store);
        (void)pthread_mutex_unlock(&header_store_mutex);
        request.max_headers = BTCN_P2P_MAX_HEADERS_PER_RESPONSE;
        if (!btcn_getheaders_v2_encode(&request, request_payload) ||
            !btcF_p2p_send_frame_fd(peer_fd, network_magic, "getheaders",
                request_payload, sizeof(request_payload), frame,
                BTCN_NODE_FRAME_SIZE)) goto done;
    }

    while (running &&
           btcF_p2p_receive_frame_fd(peer_fd, network_magic, frame,
                                     BTCN_NODE_FRAME_SIZE, command,
                                     &payload, &payload_size)) {
        if (strcmp(command, "ping") == 0 && payload_size == 8u) {
            uint8_t pong_nonce[8];
            memcpy(pong_nonce, payload, sizeof(pong_nonce));
            if (!btcF_p2p_send_frame_fd(peer_fd, network_magic, "pong",
                                        pong_nonce, sizeof(pong_nonce), frame,
                                        BTCN_NODE_FRAME_SIZE))
                break;
        } else if (strcmp(command, "pong") == 0 && payload_size == 8u) {
            continue;
        } else if (strcmp(command, "getblock") == 0 && payload_size == 32u) {
            if (!send_stored_block(peer_fd, network_magic, payload, frame,
                                   BTCN_NODE_FRAME_SIZE)) break;
        } else if (strcmp(command, "block") == 0) {
            if (!accept_block_payload(payload, payload_size) ||
                !request_next_block(peer_fd, network_magic, frame,
                                    BTCN_NODE_FRAME_SIZE)) break;
        } else if (strcmp(command, "getheaders") == 0) {
            btcn_getheaders_v2 request;
            btcF_block_header *headers;
            size_t header_count = 0u, encoded_size = 0u;
            uint8_t *headers_payload;
            uint8_t *send_frame;
            bool collected;
            if (!btcn_getheaders_v2_decode(payload, payload_size, &request)) break;
            headers = (btcF_block_header *)calloc(request.max_headers, sizeof(*headers));
            headers_payload = (uint8_t *)malloc(BTCF_P2P_MAX_PAYLOAD_SIZE);
            send_frame = (uint8_t *)malloc(BTCN_NODE_FRAME_SIZE);
            if (headers == NULL || headers_payload == NULL || send_frame == NULL) {
                free(headers); free(headers_payload); free(send_frame); break;
            }
            (void)pthread_mutex_lock(&header_store_mutex);
            collected = btcn_getheaders_v2_collect(&request, header_store,
                headers, request.max_headers, &header_count);
            (void)pthread_mutex_unlock(&header_store_mutex);
            if (collected && header_count > 0u &&
                btcF_p2p_headers_encode(headers, header_count, headers_payload,
                    BTCF_P2P_MAX_PAYLOAD_SIZE, &encoded_size)) {
                collected = btcF_p2p_send_frame_fd(peer_fd, network_magic,
                    "headers", headers_payload, encoded_size, send_frame,
                    BTCN_NODE_FRAME_SIZE);
            }
            free(headers); free(headers_payload); free(send_frame);
            if (!collected) break;
        } else if (strcmp(command, "headers") == 0) {
            btcF_block_header *headers;
            size_t header_count = 0u;
            btcF_block_header tip;
            btcn_getheaders_v2 request;
            uint8_t request_payload[BTCN_P2P_GETHEADERS_V2_SIZE];
            bool accepted = false;
            headers = (btcF_block_header *)calloc(
                BTCN_P2P_MAX_HEADERS_PER_RESPONSE, sizeof(*headers));
            if (headers == NULL) break;
            if (btcF_p2p_headers_decode(payload, payload_size, headers,
                    BTCN_P2P_MAX_HEADERS_PER_RESPONSE, &header_count) &&
                header_count > 0u) {
                (void)pthread_mutex_lock(&header_store_mutex);
                if (btcn_header_store_get_tip(header_store, &tip) &&
                    btcF_p2p_headers_extend_tip(&tip, headers, header_count)) {
                    accepted = btcn_header_store_append_batch(
                        header_store, headers, header_count);
                }
                request.start_height = btcn_header_store_count(header_store);
                (void)pthread_mutex_unlock(&header_store_mutex);
            }
            free(headers);
            if (!accepted) break;
            if (!request_next_block(peer_fd, network_magic, frame,
                                    BTCN_NODE_FRAME_SIZE)) break;
            request.max_headers = BTCN_P2P_MAX_HEADERS_PER_RESPONSE;
            if (!btcn_getheaders_v2_encode(&request, request_payload) ||
                !btcF_p2p_send_frame_fd(peer_fd, network_magic, "getheaders",
                    request_payload, sizeof(request_payload), frame,
                    BTCN_NODE_FRAME_SIZE)) break;
        } else if (strcmp(command, "getaddr") == 0 && payload_size == 0u) {
            btcn_peer_address_v1 known[BTCN_ADDR_V1_MAX_PEERS];
            uint8_t address_payload[BTCN_ADDR_V1_MAX_PAYLOAD];
            size_t known_count, address_size = 0u;
            (void)pthread_mutex_lock(&peer_book_mutex);
            known_count = btcn_peer_book_v1_export(&peer_book, known,
                                                    BTCN_ADDR_V1_MAX_PEERS);
            (void)pthread_mutex_unlock(&peer_book_mutex);
            if (!btcn_addr_v1_encode(known, known_count, address_payload,
                                     sizeof(address_payload), &address_size) ||
                !btcF_p2p_send_frame_fd(peer_fd, network_magic, "addr",
                    address_payload, address_size, frame,
                    BTCN_NODE_FRAME_SIZE)) break;
        } else if (strcmp(command, "addr") == 0) {
            btcn_peer_address_v1 advertised[BTCN_ADDR_V1_MAX_PEERS];
            size_t advertised_count = 0u, i;
            int book_changed = 0;
            if (!btcn_addr_v1_decode(payload, payload_size,
                    (uint32_t)time(NULL), 300u, advertised,
                    BTCN_ADDR_V1_MAX_PEERS, &advertised_count)) break;
            for (i = 0u; i < advertised_count; ++i) {
                char host[INET_ADDRSTRLEN], target[256];
                size_t before;
                static const uint8_t mapped_prefix[12] =
                    {0u,0u,0u,0u,0u,0u,0u,0u,0u,0u,0xffu,0xffu};
                if (memcmp(advertised[i].ip, mapped_prefix, sizeof(mapped_prefix)) != 0)
                    continue;
                if (inet_ntop(AF_INET, advertised[i].ip + 12u, host,
                              sizeof(host)) == NULL ||
                    strcmp(host, "0.0.0.0") == 0 ||
                    strcmp(host, "127.0.0.1") == 0 ||
                    strncmp(host, "10.", 3u) == 0 ||
                    strncmp(host, "192.168.", 8u) == 0 ||
                    (strncmp(host, "172.", 4u) == 0 &&
                     atoi(host + 4) >= 16 && atoi(host + 4) <= 31))
                    continue;
                (void)pthread_mutex_lock(&peer_book_mutex);
                before = peer_book.count;
                if (btcn_peer_book_v1_add(&peer_book, &advertised[i]) &&
                    peer_book.count > before) {
                    book_changed = 1;
                    (void)snprintf(target, sizeof(target), "%s:%u", host,
                                   (unsigned int)advertised[i].port);
                } else {
                    target[0] = '\0';
                }
                (void)pthread_mutex_unlock(&peer_book_mutex);
                if (target[0] != '\0' && running)
                    (void)start_reconnect_peer(target, network_magic, local);
            }
            if (book_changed) {
                (void)pthread_mutex_lock(&peer_book_mutex);
                (void)btcn_peer_book_v1_save(&peer_book, peer_book_path);
                (void)pthread_mutex_unlock(&peer_book_mutex);
            }
        } else {
            break;
        }
    }

done:
    if (ready) {
        (void)printf("BTCN peer disconnected\n");
        (void)fflush(stdout);
    }
    free(frame);
    if (socket_registered) unregister_peer_socket(peer_fd);
    (void)close(peer_fd);
}

static void release_inbound_peer_slot(void)
{
    (void)pthread_mutex_lock(&inbound_peer_mutex);
    if (inbound_peer_workers > 0u) --inbound_peer_workers;
    (void)pthread_cond_broadcast(&peer_worker_condition);
    (void)pthread_mutex_unlock(&inbound_peer_mutex);
}

static void release_reconnect_peer_slot(void)
{
    (void)pthread_mutex_lock(&inbound_peer_mutex);
    if (reconnect_peer_workers > 0u) --reconnect_peer_workers;
    (void)pthread_cond_broadcast(&peer_worker_condition);
    (void)pthread_mutex_unlock(&inbound_peer_mutex);
}

typedef struct {
    int socket_fd;
    uint8_t network_magic[4];
    btcF_p2p_version_message local;
} peer_worker_args;

static void *peer_worker(void *opaque)
{
    peer_worker_args *args = (peer_worker_args *)opaque;
    if (args != NULL) {
        handle_peer(args->socket_fd, args->network_magic, &args->local);
        release_inbound_peer_slot();
        free(args);
    }
    return NULL;
}

static int spawn_peer_worker(
    int socket_fd, const uint8_t network_magic[4],
    const btcF_p2p_version_message *local)
{
    peer_worker_args *args;
    pthread_t thread;
    (void)pthread_mutex_lock(&inbound_peer_mutex);
    if (inbound_peer_workers >= BTCN_NODE_MAX_INBOUND_PEERS) {
        (void)pthread_mutex_unlock(&inbound_peer_mutex);
        (void)close(socket_fd);
        return 0;
    }
    ++inbound_peer_workers;
    (void)pthread_mutex_unlock(&inbound_peer_mutex);

    args = (peer_worker_args *)calloc(1u, sizeof(*args));
    if (args == NULL) {
        release_inbound_peer_slot();
        (void)close(socket_fd);
        return 0;
    }
    args->socket_fd = socket_fd;
    memcpy(args->network_magic, network_magic, 4u);
    args->local = *local;
    if (pthread_create(&thread, NULL, peer_worker, args) != 0) {
        free(args);
        release_inbound_peer_slot();
        (void)close(socket_fd);
        return 0;
    }
    (void)pthread_detach(thread);
    return 1;
}

static int connect_target(const char *target)
{
    char host[256], service[6];
    const char *separator;
    size_t host_size;
    struct addrinfo hints, *addresses = NULL, *entry;
    int socket_fd = -1, attempt;

    if (target == NULL) return -1;
    separator = strrchr(target, ':');
    if (separator == NULL) return -1;
    host_size = (size_t)(separator - target);
    if (host_size == 0u || host_size >= sizeof(host)) return -1;
    memcpy(host, target, host_size);
    host[host_size] = '\0';
    if (!parse_port(separator + 1, service)) return -1;

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    if (getaddrinfo(host, service, &hints, &addresses) != 0) return -1;

    for (attempt = 0; attempt < 10 && socket_fd < 0 && running; ++attempt) {
        for (entry = addresses; entry != NULL && running; entry = entry->ai_next) {
            int candidate = socket(entry->ai_family, entry->ai_socktype,
                                   entry->ai_protocol);
            int original_flags, connected = 0;
            if (candidate < 0) continue;
            original_flags = fcntl(candidate, F_GETFL, 0);
            if (original_flags < 0 ||
                fcntl(candidate, F_SETFL, original_flags | O_NONBLOCK) != 0) {
                (void)close(candidate);
                continue;
            }
            if (connect(candidate, entry->ai_addr, entry->ai_addrlen) == 0) {
                connected = 1;
            } else if (errno == EINPROGRESS) {
                struct pollfd wait_socket;
                int poll_result;
                int connection_error = 0;
                socklen_t error_size = sizeof(connection_error);
                wait_socket.fd = candidate;
                wait_socket.events = POLLOUT;
                wait_socket.revents = 0;
                do {
                    poll_result = poll(&wait_socket, 1u, 5000);
                } while (poll_result < 0 && errno == EINTR && running);
                if (poll_result > 0 &&
                    getsockopt(candidate, SOL_SOCKET, SO_ERROR,
                               &connection_error, &error_size) == 0 &&
                    connection_error == 0)
                    connected = 1;
            }
            if (connected &&
                fcntl(candidate, F_SETFL, original_flags) == 0) {
                socket_fd = candidate;
                break;
            }
            (void)close(candidate);
        }
        if (socket_fd < 0 && running) (void)sleep(1u);
    }
    freeaddrinfo(addresses);
    return socket_fd;
}

static int load_peer_file(const char *path, char peers[16][256], size_t *peer_count)
{
    FILE *file;
    char line[512];
    if (path == NULL || peers == NULL || peer_count == NULL) return 0;
    file = fopen(path, "r");
    if (file == NULL) return 0;
    while (fgets(line, sizeof(line), file) != NULL) {
        char *start = line, *end, *separator;
        size_t length;
        char service[6];
        while (*start != '\0' && (*start == ' ' || *start == '\t')) ++start;
        if (*start == '\0' || *start == '\n' || *start == '#') continue;
        end = start + strlen(start);
        while (end > start && (end[-1] == '\n' || end[-1] == '\r' ||
               end[-1] == ' ' || end[-1] == '\t')) --end;
        *end = '\0';
        length = (size_t)(end - start);
        separator = strrchr(start, ':');
        if (length == 0u || length >= sizeof(peers[0]) || separator == NULL ||
            separator == start || !parse_port(separator + 1, service) ||
            *peer_count >= 16u) {
            (void)fclose(file);
            return 0;
        }
        memcpy(peers[*peer_count], start, length + 1u);
        ++(*peer_count);
    }
    if (ferror(file)) {
        (void)fclose(file);
        return 0;
    }
    (void)fclose(file);
    return 1;
}

typedef struct {
    int socket_fd;
    SSL_CTX *context;
} rpc_worker_args;

static void *rpc_worker(void *opaque)
{
    rpc_worker_args *args = (rpc_worker_args *)opaque;
    SSL *ssl = NULL;
    char request[4096];
    char response[1024];
    const char *body;
    const char *status;
    size_t used = 0u;
    int written;
    struct timeval timeout;

    if (args == NULL) return NULL;
    timeout.tv_sec = 5;
    timeout.tv_usec = 0;
    (void)setsockopt(args->socket_fd, SOL_SOCKET, SO_RCVTIMEO,
                     &timeout, sizeof(timeout));
    ssl = SSL_new(args->context);
    if (ssl == NULL || SSL_set_fd(ssl, args->socket_fd) != 1 ||
        SSL_accept(ssl) != 1) goto done;

    while (used + 1u < sizeof(request)) {
        int received = SSL_read(ssl, request + used,
                                (int)(sizeof(request) - used - 1u));
        if (received <= 0) goto done;
        used += (size_t)received;
        request[used] = '\0';
        if (strstr(request, "\r\n\r\n") != NULL) break;
    }
    if (used == 0u || strstr(request, "\r\n\r\n") == NULL) goto done;

    {
        char method[8] = {0}, path[128] = {0};
        char expected[160];
        const char *authorization = strstr(request, "Authorization: Bearer ");
        int expected_size = snprintf(expected, sizeof(expected), "Authorization: Bearer %s", rpc_bearer_token);
        if (expected_size <= 0 || (size_t)expected_size >= sizeof(expected) ||
            authorization == NULL || strncmp(authorization, expected, (size_t)expected_size) != 0 ||
            (authorization[expected_size] != '\r' && authorization[expected_size] != '\n')) {
            status = "401 Unauthorized";
            body = "{\"error\":\"unauthorized\"}";
        } else if (sscanf(request, "%7s %127s", method, path) == 2 &&
                   strcmp(method, "GET") == 0 && strcmp(path, "/health") == 0) {
            status = "200 OK";
            body = "{\"status\":\"ok\",\"network\":\"BTCN\",\"protocol_version\":\"2\"}";
        } else {
            status = "404 Not Found";
            body = "{\"error\":\"not_found\"}";
        }
    }
    written = snprintf(response, sizeof(response),
        "HTTP/1.1 %s\r\nContent-Type: application/json\r\n"
        "Cache-Control: no-store\r\nConnection: close\r\n"
        "Content-Length: %zu\r\n\r\n%s",
        status, strlen(body), body);
    if (written > 0 && (size_t)written < sizeof(response))
        (void)SSL_write(ssl, response, written);

done:
    if (ssl != NULL) {
        (void)SSL_shutdown(ssl);
        SSL_free(ssl);
    }
    (void)close(args->socket_fd);
    free(args);
    return NULL;
}

static void *rpc_accept_loop(void *opaque)
{
    int listener = *(const int *)opaque;
    while (running) {
        int socket_fd = accept(listener, NULL, NULL);
        rpc_worker_args *args;
        pthread_t thread;
        if (socket_fd < 0) {
            if (!running) break;
            continue;
        }
        args = (rpc_worker_args *)calloc(1u, sizeof(*args));
        if (args == NULL) { (void)close(socket_fd); continue; }
        args->socket_fd = socket_fd;
        args->context = rpc_ssl_context;
        if (pthread_create(&thread, NULL, rpc_worker, args) != 0) {
            free(args);
            (void)close(socket_fd);
            continue;
        }
        (void)pthread_detach(thread);
    }
    return NULL;
}

typedef struct {
    char target[256];
    uint8_t network_magic[4];
    btcF_p2p_version_message local;
} reconnect_peer_args;

static void *reconnect_peer_worker(void *opaque)
{
    reconnect_peer_args *args = (reconnect_peer_args *)opaque;
    if (args == NULL) return NULL;
    while (running) {
        int peer_fd = connect_target(args->target);
        if (!running) {
            if (peer_fd >= 0) (void)close(peer_fd);
            break;
        }
        if (peer_fd < 0) {
            unsigned int delay;
            for (delay = 0u; delay < 5u && running; ++delay) (void)sleep(1u);
            continue;
        }
        (void)printf("BTCN outbound peer connected: %s\n", args->target);
        (void)fflush(stdout);
        handle_peer(peer_fd, args->network_magic, &args->local);
        if (running) {
            unsigned int delay;
            for (delay = 0u; delay < 5u && running; ++delay) (void)sleep(1u);
        }
    }
    free(args);
    release_reconnect_peer_slot();
    return NULL;
}

static int start_reconnect_peer(const char *target,
    const uint8_t network_magic[4],
    const btcF_p2p_version_message *local)
{
    reconnect_peer_args *args;
    pthread_t thread;
    args = (reconnect_peer_args *)calloc(1u, sizeof(*args));
    if (args == NULL) return 0;
    if (target == NULL || strlen(target) >= sizeof(args->target)) {
        free(args);
        return 0;
    }
    memcpy(args->target, target, strlen(target) + 1u);
    memcpy(args->network_magic, network_magic, 4u);
    args->local = *local;
    (void)pthread_mutex_lock(&inbound_peer_mutex);
    ++reconnect_peer_workers;
    (void)pthread_mutex_unlock(&inbound_peer_mutex);
    if (pthread_create(&thread, NULL, reconnect_peer_worker, args) != 0) {
        free(args);
        release_reconnect_peer_slot();
        return 0;
    }
    (void)pthread_detach(thread);
    return 1;
}

static int start_https_health(
    const char *port, const char *certificate_path, const char *private_key_path)
{
    pthread_t thread;
    static int listener_fd;
    rpc_ssl_context = SSL_CTX_new(TLS_server_method());
    if (rpc_ssl_context == NULL ||
        SSL_CTX_set_min_proto_version(rpc_ssl_context, TLS1_2_VERSION) != 1 ||
        SSL_CTX_use_certificate_chain_file(rpc_ssl_context, certificate_path) != 1 ||
        SSL_CTX_use_PrivateKey_file(rpc_ssl_context, private_key_path, SSL_FILETYPE_PEM) != 1 ||
        SSL_CTX_check_private_key(rpc_ssl_context) != 1)
        return 0;
    listener_fd = create_loopback_listener(port);
    if (listener_fd < 0 ||
        pthread_create(&thread, NULL, rpc_accept_loop, &listener_fd) != 0) {
        if (listener_fd >= 0) (void)close(listener_fd);
        listener_fd = -1;
        return 0;
    }
    (void)pthread_detach(thread);
    return 1;
}

static void usage(const char *program)
{
    (void)fprintf(stderr,
        "Bitcoin Network Node bootstrap (experimental)\n"
        "Usage: %s [--listen PORT] [--headers-file FILE] [--blocks-file FILE] [--connect HOST:PORT ...] [--peers-file FILE] [--rpc-listen PORT --tls-cert FILE --tls-key FILE --rpc-token-file FILE]\n"
        "Bitcoin Network Testnet V1 identity is built in.\n",
        program);
}

int btcn_node_run(int argc, char **argv)
{
    uint8_t network_magic[4], chain_id[32], genesis_hash[32];
    char port[6] = "19444", rpc_port[6] = {0};
    const char *headers_path = "btcn-testnet-headers.dat";
    const char *blocks_path = "btcn-testnet-blocks.dat";
    const char *peers_path = NULL;
    char *tls_certificate = NULL, *tls_private_key = NULL, *rpc_token_path = NULL;
    char peer_targets[16][256];
    size_t peer_count = 0u, peer_index;
    btcF_p2p_version_message local;
    int i, listener;

    if (stop_requested) return EXIT_SUCCESS;
    memset(&local, 0, sizeof(local));
    if (!decode_hex(BTCN_TESTNET_V1_NETWORK_MAGIC_HEX, network_magic, sizeof(network_magic)) ||
        !decode_hex(BTCN_TESTNET_V1_CHAIN_ID_HEX, chain_id, sizeof(chain_id)) ||
        !decode_hex(BTCN_TESTNET_V1_GENESIS_HASH_HEX, genesis_hash, sizeof(genesis_hash))) return EXIT_FAILURE;
    if ((argc - 1) % 2 != 0) { usage(argv[0]); return EXIT_FAILURE; }
    for (i = 1; i + 1 < argc; i += 2) {
        if (strcmp(argv[i], "--listen") == 0) {
            if (!parse_port(argv[i + 1], port)) { usage(argv[0]); return EXIT_FAILURE; }
        } else if (strcmp(argv[i], "--blocks-file") == 0) {
            if (argv[i + 1][0] == 0) { usage(argv[0]); return EXIT_FAILURE; }
            blocks_path = argv[i + 1];
        } else if (strcmp(argv[i], "--headers-file") == 0) {
            if (argv[i + 1][0] == '\0') { usage(argv[0]); return EXIT_FAILURE; }
            headers_path = argv[i + 1];
        } else if (strcmp(argv[i], "--rpc-listen") == 0) {
            if (!parse_port(argv[i + 1], rpc_port)) { usage(argv[0]); return EXIT_FAILURE; }
        } else if (strcmp(argv[i], "--tls-cert") == 0) {
            tls_certificate = argv[i + 1];
        } else if (strcmp(argv[i], "--tls-key") == 0) {
            tls_private_key = argv[i + 1];
        } else if (strcmp(argv[i], "--rpc-token-file") == 0) {
            rpc_token_path = argv[i + 1];
        } else if (strcmp(argv[i], "--connect") == 0) {
            size_t target_size = strlen(argv[i + 1]);
            if (peer_count >= 16u || target_size == 0u || target_size >= sizeof(peer_targets[0])) { usage(argv[0]); return EXIT_FAILURE; }
            memcpy(peer_targets[peer_count], argv[i + 1], target_size + 1u);
            ++peer_count;
        } else if (strcmp(argv[i], "--peers-file") == 0) {
            if (argv[i + 1][0] == '\0' || peers_path != NULL) { usage(argv[0]); return EXIT_FAILURE; }
            peers_path = argv[i + 1];
        } else if (strcmp(argv[i], "--peer-book-file") == 0) {
            if (argv[i + 1][0] == '\0' ||
                strlen(argv[i + 1]) >= sizeof(peer_book_path)) { usage(argv[0]); return EXIT_FAILURE; }
            (void)snprintf(peer_book_path, sizeof(peer_book_path), "%s", argv[i + 1]);
        } else {
            usage(argv[0]);
            return EXIT_FAILURE;
        }
    }
    if (port[0] == '\0') {
        usage(argv[0]);
        return EXIT_FAILURE;
    }

    if (peers_path != NULL && !load_peer_file(peers_path, peer_targets, &peer_count)) {
        (void)fprintf(stderr, "Unable to load valid BTCN peers from %s\n", peers_path);
        return EXIT_FAILURE;
    }

    if ((rpc_port[0] != '\0') != (tls_certificate != NULL) ||
        (rpc_port[0] != '\0') != (tls_private_key != NULL) ||
        (rpc_port[0] != '\0') != (rpc_token_path != NULL)) {
        usage(argv[0]);
        return EXIT_FAILURE;
    }
    if (rpc_token_path != NULL) {
        FILE *token_file = fopen(rpc_token_path, "r");
        size_t token_length;
        if (token_file == NULL || fgets(rpc_bearer_token, sizeof(rpc_bearer_token), token_file) == NULL) {
            if (token_file != NULL) (void)fclose(token_file);
            (void)fprintf(stderr, "Unable to read localhost RPC token.\n");
            return EXIT_FAILURE;
        }
        (void)fclose(token_file);
        token_length = strlen(rpc_bearer_token);
        while (token_length > 0u && (rpc_bearer_token[token_length - 1u] == '\n' || rpc_bearer_token[token_length - 1u] == '\r'))
            rpc_bearer_token[--token_length] = '\0';
        if (token_length < 32u || token_length > 128u) {
            (void)fprintf(stderr, "Localhost RPC token must contain 32 to 128 characters.\n");
            return EXIT_FAILURE;
        }
    }

    {
        btcF_block_header genesis = btcn_testnet_v1_genesis_header();
        header_store = btcn_header_store_open(headers_path, &genesis);
        block_store = btcn_block_store_v1_open(blocks_path, &genesis);
        if (header_store == NULL || block_store == NULL) {
            (void)fprintf(stderr, "Unable to open or validate Testnet header store: %s\n", headers_path);
            return EXIT_FAILURE;
        }
    }

    btcn_peer_book_v1_init(&peer_book);
    (void)btcn_peer_book_v1_load(&peer_book, peer_book_path,
                                 (uint32_t)time(NULL), 30u * 24u * 60u * 60u,
                                 300u);
    local.minimum_protocol_version = 2u;
    local.maximum_protocol_version = 2u;
    local.services = 1u;
    local.timestamp = (uint64_t)time(NULL);
    local.start_height = 0u;
    memcpy(local.chain_id, chain_id, sizeof(chain_id));
    memcpy(local.genesis_hash, genesis_hash, sizeof(genesis_hash));
    if (RAND_bytes((unsigned char *)&local.nonce, sizeof(local.nonce)) != 1 ||
        local.nonce == 0u) {
        (void)fprintf(stderr, "Unable to create a secure node nonce.\n");
        return EXIT_FAILURE;
    }

    listener = create_listener(port);
    if (listener < 0) {
        (void)fprintf(stderr, "Unable to bind BTCN P2P listener on port %s.\n", port);
        return EXIT_FAILURE;
    }
    node_listener_fd = listener;
    {
        struct sigaction action;
        memset(&action, 0, sizeof(action));
        action.sa_handler = stop_node;
        sigemptyset(&action.sa_mask);
        action.sa_flags = 0;
        (void)sigaction(SIGINT, &action, NULL);
        (void)sigaction(SIGTERM, &action, NULL);
    }
    (void)printf("%s node transport listening on port %s\n",
                 BTCN_NETWORK_NAME, port);
    (void)printf("Testnet header and persistent block synchronization enabled; transaction relay and consensus remain gated.\n");
    (void)printf("Persistent peer discovery enabled; learned IPv4 peers are exchanged and redialed.\n");
    if (rpc_port[0] != '\0') {
        if (!start_https_health(rpc_port, tls_certificate, tls_private_key)) {
            (void)fprintf(stderr, "Unable to start HTTPS health API. Check certificate, key, and port.\n");
            (void)close(listener);
            node_listener_fd = -1;
            return EXIT_FAILURE;
        }
        (void)printf("HTTPS health endpoint listening on port %s\n", rpc_port);
    }
    (void)fflush(stdout);

    for (peer_index = 0u; peer_index < peer_count; ++peer_index) {
        if (!start_reconnect_peer(peer_targets[peer_index], network_magic, &local)) {
            (void)fprintf(stderr, "Unable to start reconnect worker for %s\n", peer_targets[peer_index]);
        }
    }
    {
        btcn_peer_address_v1 saved[BTCN_ADDR_V1_MAX_PEERS];
        size_t saved_count, saved_index;
        (void)pthread_mutex_lock(&peer_book_mutex);
        saved_count = btcn_peer_book_v1_export(&peer_book, saved,
                                                BTCN_ADDR_V1_MAX_PEERS);
        (void)pthread_mutex_unlock(&peer_book_mutex);
        for (saved_index = 0u; saved_index < saved_count; ++saved_index) {
            char host[INET_ADDRSTRLEN], target[256];
            static const uint8_t mapped_prefix[12] =
                {0u,0u,0u,0u,0u,0u,0u,0u,0u,0u,0xffu,0xffu};
            if (memcmp(saved[saved_index].ip, mapped_prefix,
                       sizeof(mapped_prefix)) != 0 ||
                inet_ntop(AF_INET, saved[saved_index].ip + 12u, host,
                          sizeof(host)) == NULL)
                continue;
            (void)snprintf(target, sizeof(target), "%s:%u", host,
                           (unsigned int)saved[saved_index].port);
            if (!start_reconnect_peer(target, network_magic, &local))
                (void)fprintf(stderr, "Unable to restart saved BTCN peer %s\n", target);
        }
    }

    while (running) {
        int peer_fd = accept(listener, NULL, NULL);
        if (peer_fd < 0) {
            if (!running) break;
            if (errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK) continue;
            continue;
        }
        (void)spawn_peer_worker(peer_fd, network_magic, &local);
    }
    (void)close(listener);
    node_listener_fd = -1;
    shutdown_active_peer_sockets();
    /* Detached peer workers must finish before the shared header store closes. */
    (void)pthread_mutex_lock(&inbound_peer_mutex);
    while (inbound_peer_workers != 0u || reconnect_peer_workers != 0u)
        (void)pthread_cond_wait(&peer_worker_condition, &inbound_peer_mutex);
    (void)pthread_mutex_unlock(&inbound_peer_mutex);
    btcn_header_store_close(header_store);
    header_store = NULL;
    btcn_block_store_v1_close(block_store);
    block_store = NULL;
    return EXIT_SUCCESS;
}

int main(int argc, char **argv)
{
    return btcn_node_run(argc, argv);
}
