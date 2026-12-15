#define _POSIX_C_SOURCE 200809L
#include "btcn_header_store.h"

#include <assert.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

int main(void)
{
    btcF_block_header genesis, one, two, tip, loaded;
    btcn_header_store *store;
    uint8_t hash[32];
    char path[128];

    memset(&genesis, 0, sizeof(genesis));
    genesis.version = BTCF_BLOCK_HEADER_V1_VERSION;
    genesis.height = 0u;
    genesis.timestamp = 100u;
    assert(btcF_block_header_hash(&genesis, hash));

    (void)snprintf(path, sizeof(path), "/tmp/btcn_headers_%ld.dat",
                   (long)getpid());
    (void)unlink(path);
    store = btcn_header_store_open(path, &genesis);
    assert(store != NULL);
    assert(btcn_header_store_count(store) == 1u);

    memset(&one, 0, sizeof(one));
    one.version = BTCF_BLOCK_HEADER_V1_VERSION;
    one.height = 1u;
    one.timestamp = 101u;
    memcpy(one.previous_block_hash, hash, sizeof(hash));
    assert(btcn_header_store_append(store, &one));
    assert(btcF_block_header_hash(&one, hash));

    two = one;
    two.height = 2u;
    two.timestamp = 102u;
    memcpy(two.previous_block_hash, hash, sizeof(hash));
    assert(btcn_header_store_append(store, &two));
    assert(btcn_header_store_count(store) == 3u);

    {
        char batch_path[128];
        btcn_header_store *batch_store;
        btcF_block_header invalid_batch[2], three;
        (void)snprintf(batch_path, sizeof(batch_path), "/tmp/btcn_batch_%ld.dat",
                       (long)getpid());
        (void)unlink(batch_path);
        batch_store = btcn_header_store_open(batch_path, &genesis);
        assert(batch_store != NULL);
        {
            btcF_block_header batch[2] = {one, two};
            assert(btcn_header_store_append_batch(batch_store, batch, 2u));
        }
        assert(btcn_header_store_count(batch_store) == 3u);
        three = two;
        three.height = 3u;
        three.timestamp = 103u;
        assert(btcF_block_header_hash(&two, hash));
        memcpy(three.previous_block_hash, hash, sizeof(hash));
        invalid_batch[0] = three;
        invalid_batch[1] = one;
        assert(!btcn_header_store_append_batch(batch_store, invalid_batch, 2u));
        assert(btcn_header_store_count(batch_store) == 3u);
        assert(btcn_header_store_get_tip(batch_store, &tip));
        assert(tip.height == 2u);
        btcn_header_store_close(batch_store);

        /* The committed batch must survive a full close/reopen replay. */
        batch_store = btcn_header_store_open(batch_path, &genesis);
        assert(batch_store != NULL);
        assert(btcn_header_store_count(batch_store) == 3u);
        assert(btcn_header_store_get_tip(batch_store, &tip));
        assert(tip.height == 2u);
        assert(btcn_header_store_get(batch_store, 2u, &loaded));
        assert(loaded.height == 2u);
        btcn_header_store_close(batch_store);
        assert(unlink(batch_path) == 0);
    }
    assert(btcn_header_store_get(store, 1u, &loaded));
    assert(loaded.height == 1u);
    assert(btcn_header_store_get_tip(store, &tip));
    assert(tip.height == 2u);
    assert(!btcn_header_store_append(store, &one));
    btcn_header_store_close(store);

    {
        int fd = open(path, O_WRONLY | O_APPEND);
        static const uint8_t interrupted_record[7] =
            {0x42u, 0x54u, 0x43u, 0x4eu, 0x01u, 0x02u, 0x03u};
        assert(fd >= 0);
        assert(write(fd, interrupted_record, sizeof(interrupted_record)) ==
               (ssize_t)sizeof(interrupted_record));
        assert(close(fd) == 0);
    }

    store = btcn_header_store_open(path, &genesis);
    assert(store != NULL);
    assert(btcn_header_store_count(store) == 3u);
    assert(btcn_header_store_get_tip(store, &tip));
    assert(tip.height == 2u);
    btcn_header_store_close(store);

    genesis.timestamp = 999u;
    assert(btcn_header_store_open(path, &genesis) == NULL);
    assert(unlink(path) == 0);
    return 0;
}
