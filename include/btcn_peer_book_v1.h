#ifndef BTCN_PEER_BOOK_V1_H
#define BTCN_PEER_BOOK_V1_H

#include "btcn_peer_discovery_v1.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define BTCN_PEER_BOOK_V1_CAPACITY BTCN_ADDR_V1_MAX_PEERS

typedef struct {
    btcn_peer_address_v1 entries[BTCN_PEER_BOOK_V1_CAPACITY];
    size_t count;
} btcn_peer_book_v1;

void btcn_peer_book_v1_init(btcn_peer_book_v1 *book);
bool btcn_peer_book_v1_add(btcn_peer_book_v1 *book,
                           const btcn_peer_address_v1 *peer);
size_t btcn_peer_book_v1_export(const btcn_peer_book_v1 *book,
                                btcn_peer_address_v1 *output,
                                size_t capacity);
/* Persist the canonical addr-v1 payload using write-then-rename semantics. */
bool btcn_peer_book_v1_save(const btcn_peer_book_v1 *book, const char *path);
bool btcn_peer_book_v1_load(btcn_peer_book_v1 *book, const char *path,
                            uint32_t now, uint32_t max_age,
                            uint32_t max_future_skew);

#endif
