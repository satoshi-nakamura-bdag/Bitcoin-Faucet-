#include "btcn_peer_book_v1.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static btcn_peer_address_v1 peer(unsigned int last, uint16_t port,
                                 uint32_t timestamp)
{
    btcn_peer_address_v1 value;
    memset(&value, 0, sizeof(value));
    value.timestamp = timestamp;
    value.services = 1u;
    value.ip[10] = 0xffu;
    value.ip[11] = 0xffu;
    value.ip[15] = (uint8_t)last;
    value.port = port;
    return value;
}

int main(void)
{
    btcn_peer_book_v1 book, loaded;
    btcn_peer_address_v1 a = peer(1u, 19444u, 100u);
    btcn_peer_address_v1 refreshed = peer(1u, 19444u, 110u);
    btcn_peer_address_v1 b = peer(2u, 19444u, 100u);
    btcn_peer_address_v1 output[4];
    const char *path = "btcn-peer-book-v1-test.dat";
    btcn_peer_book_v1_init(&book);
    assert(btcn_peer_book_v1_add(&book, &a));
    assert(btcn_peer_book_v1_add(&book, &b));
    assert(btcn_peer_book_v1_add(&book, &refreshed));
    assert(book.count == 2u);
    assert(btcn_peer_book_v1_export(&book, output, 4u) == 2u);
    assert(output[0].timestamp == 110u);
    assert(btcn_peer_book_v1_save(&book, path));
    btcn_peer_book_v1_init(&loaded);
    assert(btcn_peer_book_v1_load(&loaded, path, 120u, 30u, 10u));
    assert(loaded.count == 2u);
    assert(loaded.entries[0].timestamp == 110u);
    assert(remove(path) == 0);
    assert(!btcn_peer_book_v1_add(&book, &(btcn_peer_address_v1){0}));
    puts("BTCN peer book persistence and deduplication passed.");
    return 0;
}
