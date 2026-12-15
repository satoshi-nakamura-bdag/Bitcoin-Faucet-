#include "btcn_header_store.h"
#include "btcn_testnet_v1.h"

#include <stdio.h>
#include <string.h>

static int seed_store(const char *path)
{
    btcF_block_header genesis = btcn_testnet_v1_genesis_header();
    btcF_block_header child;
    uint8_t parent_hash[BTCF_BLOCK_HASH_SIZE];
    btcn_header_store *store = btcn_header_store_open(path, &genesis);
    unsigned int index;

    if (store == NULL) return 0;
    if (btcn_header_store_count(store) != 1u) {
        btcn_header_store_close(store);
        return 0;
    }
    child = genesis;
    for (index = 1u; index <= 2u; ++index) {
        memset(&child, 0, sizeof(child));
        child.version = BTCF_BLOCK_HEADER_V1_VERSION;
        child.height = index;
        child.timestamp = genesis.timestamp + index;
        if (!btcF_block_header_hash(index == 1u ? &genesis : &child,
                                    parent_hash)) {
            btcn_header_store_close(store);
            return 0;
        }
        if (index == 1u) {
            memcpy(child.previous_block_hash, parent_hash, sizeof(parent_hash));
        } else {
            btcF_block_header previous;
            if (!btcn_header_store_get(store, index - 1u, &previous) ||
                !btcF_block_header_hash(&previous, parent_hash)) {
                btcn_header_store_close(store);
                return 0;
            }
            memcpy(child.previous_block_hash, parent_hash, sizeof(parent_hash));
        }
        if (!btcn_header_store_append(store, &child)) {
            btcn_header_store_close(store);
            return 0;
        }
    }
    btcn_header_store_close(store);
    return 1;
}

static int check_store(const char *path, uint64_t expected_count)
{
    btcF_block_header genesis = btcn_testnet_v1_genesis_header();
    btcF_block_header tip;
    btcn_header_store *store = btcn_header_store_open(path, &genesis);
    int ok;
    if (store == NULL) return 0;
    ok = btcn_header_store_count(store) == expected_count &&
         btcn_header_store_get_tip(store, &tip) &&
         tip.height + 1u == expected_count;
    btcn_header_store_close(store);
    return ok;
}

int main(int argc, char **argv)
{
    if (argc != 3) return 2;
    if (strcmp(argv[1], "seed") == 0)
        return seed_store(argv[2]) ? 0 : 1;
    if (strcmp(argv[1], "check") == 0)
        return check_store(argv[2], 3u) ? 0 : 1;
    return 2;
}
