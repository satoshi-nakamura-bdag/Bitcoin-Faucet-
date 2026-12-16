#include "btcn_peer_book_v1.h"

#include <stdio.h>
#include <string.h>

static bool same_endpoint(const btcn_peer_address_v1 *a,
                          const btcn_peer_address_v1 *b)
{
    return a->port == b->port && memcmp(a->ip, b->ip, BTCN_ADDR_V1_IP_SIZE) == 0;
}

void btcn_peer_book_v1_init(btcn_peer_book_v1 *book)
{
    if (book != NULL) memset(book, 0, sizeof(*book));
}

bool btcn_peer_book_v1_add(btcn_peer_book_v1 *book,
                           const btcn_peer_address_v1 *peer)
{
    size_t i;
    if (book == NULL || peer == NULL || peer->port == 0u) return false;
    for (i = 0u; i < BTCN_ADDR_V1_IP_SIZE; ++i) {
        if (peer->ip[i] != 0u) break;
    }
    if (i == BTCN_ADDR_V1_IP_SIZE) return false;
    for (i = 0u; i < book->count; ++i) {
        if (same_endpoint(&book->entries[i], peer)) {
            if (peer->timestamp >= book->entries[i].timestamp) {
                book->entries[i] = *peer;
            }
            return true;
        }
    }
    if (book->count >= BTCN_PEER_BOOK_V1_CAPACITY) return false;
    book->entries[book->count++] = *peer;
    return true;
}

size_t btcn_peer_book_v1_export(const btcn_peer_book_v1 *book,
                                btcn_peer_address_v1 *output,
                                size_t capacity)
{
    size_t count;
    if (book == NULL || (capacity != 0u && output == NULL)) return 0u;
    count = book->count < capacity ? book->count : capacity;
    if (count != 0u) memcpy(output, book->entries, count * sizeof(output[0]));
    return count;
}

bool btcn_peer_book_v1_save(const btcn_peer_book_v1 *book, const char *path)
{
    uint8_t payload[BTCN_ADDR_V1_MAX_PAYLOAD];
    size_t written = 0u;
    char temporary[1024];
    FILE *file;
    bool ok;
    if (book == NULL || path == NULL || path[0] == '\0' ||
        strlen(path) + 5u >= sizeof(temporary) ||
        !btcn_addr_v1_encode(book->entries, book->count, payload,
                             sizeof(payload), &written)) return false;
    (void)snprintf(temporary, sizeof(temporary), "%s.tmp", path);
    file = fopen(temporary, "wb");
    if (file == NULL) return false;
    ok = fwrite(payload, 1u, written, file) == written;
    if (fclose(file) != 0) ok = false;
    if (ok && rename(temporary, path) == 0) return true;
    (void)remove(temporary);
    return false;
}

bool btcn_peer_book_v1_load(btcn_peer_book_v1 *book, const char *path,
                            uint32_t now, uint32_t max_age,
                            uint32_t max_future_skew)
{
    uint8_t payload[BTCN_ADDR_V1_MAX_PAYLOAD];
    btcn_peer_address_v1 decoded[BTCN_ADDR_V1_MAX_PEERS];
    size_t size, count = 0u, i;
    FILE *file;
    btcn_peer_book_v1 candidate;
    if (book == NULL || path == NULL) return false;
    file = fopen(path, "rb");
    if (file == NULL) return false;
    size = fread(payload, 1u, sizeof(payload), file);
    if (ferror(file) || fgetc(file) != EOF) {
        (void)fclose(file);
        return false;
    }
    (void)fclose(file);
    if (!btcn_addr_v1_decode(payload, size, now, max_future_skew,
                             decoded, BTCN_ADDR_V1_MAX_PEERS, &count))
        return false;
    btcn_peer_book_v1_init(&candidate);
    for (i = 0u; i < count; ++i) {
        if (decoded[i].timestamp <= now &&
            now - decoded[i].timestamp > max_age) continue;
        if (!btcn_peer_book_v1_add(&candidate, &decoded[i])) return false;
    }
    *book = candidate;
    return true;
}
