#define _POSIX_C_SOURCE 200809L
#include "btcn_header_store.h"
#include <openssl/crypto.h>

#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define BTCN_HEADER_STORE_MAGIC "BTCNHDR1"
#define BTCN_HEADER_STORE_VERSION 1u

struct btcn_header_store {
    int fd;
    uint64_t count;
    btcF_block_header tip;
};

static void put_u32_le(uint8_t out[4], uint32_t value)
{
    out[0] = (uint8_t)value;
    out[1] = (uint8_t)(value >> 8u);
    out[2] = (uint8_t)(value >> 16u);
    out[3] = (uint8_t)(value >> 24u);
}

static uint32_t get_u32_le(const uint8_t in[4])
{
    return (uint32_t)in[0] | ((uint32_t)in[1] << 8u) |
           ((uint32_t)in[2] << 16u) | ((uint32_t)in[3] << 24u);
}

static bool read_exact_at(int fd, uint8_t *buffer, size_t size, off_t offset)
{
    size_t done = 0u;
    while (done < size) {
        ssize_t amount = pread(fd, buffer + done, size - done,
                               offset + (off_t)done);
        if (amount < 0 && errno == EINTR) continue;
        if (amount <= 0) return false;
        done += (size_t)amount;
    }
    return true;
}

static bool header_index_offset(uint64_t index, off_t *offset)
{
    const uint64_t maximum_index =
        ((uint64_t)INT64_MAX - BTCN_HEADER_STORE_FILE_HEADER_SIZE) /
        BTCF_BLOCK_HEADER_V1_SIZE;
    if (offset == NULL || index > maximum_index) return false;
    *offset = (off_t)BTCN_HEADER_STORE_FILE_HEADER_SIZE +
              (off_t)index * (off_t)BTCF_BLOCK_HEADER_V1_SIZE;
    return true;
}

static bool write_exact(int fd, const uint8_t *buffer, size_t size)
{
    size_t done = 0u;
    while (done < size) {
        ssize_t amount = write(fd, buffer + done, size - done);
        if (amount < 0 && errno == EINTR) continue;
        if (amount <= 0) return false;
        done += (size_t)amount;
    }
    return true;
}

static bool initialize_file(int fd, const btcF_block_header *genesis)
{
    uint8_t prefix[BTCN_HEADER_STORE_FILE_HEADER_SIZE];
    uint8_t encoded[BTCF_BLOCK_HEADER_V1_SIZE];
    memset(prefix, 0, sizeof(prefix));
    memcpy(prefix, BTCN_HEADER_STORE_MAGIC, 8u);
    put_u32_le(prefix + 8u, BTCN_HEADER_STORE_VERSION);
    put_u32_le(prefix + 12u, BTCF_BLOCK_HEADER_V1_SIZE);
    return btcF_block_header_serialize(genesis, encoded, sizeof(encoded)) &&
           lseek(fd, 0, SEEK_SET) == 0 &&
           write_exact(fd, prefix, sizeof(prefix)) &&
           write_exact(fd, encoded, sizeof(encoded)) &&
           fsync(fd) == 0;
}

btcn_header_store *btcn_header_store_open(
    const char *path, const btcF_block_header *expected_genesis)
{
    btcn_header_store *store;
    struct stat info;
    uint8_t prefix[BTCN_HEADER_STORE_FILE_HEADER_SIZE];
    uint8_t encoded[BTCF_BLOCK_HEADER_V1_SIZE];
    uint8_t expected_genesis_bytes[BTCF_BLOCK_HEADER_V1_SIZE];
    btcF_block_header current, previous;
    off_t offset;
    uint64_t count;
    int fd;
    bool created = false;

    if (path == NULL || path[0] == '\0' || expected_genesis == NULL ||
        expected_genesis->height != 0u ||
        !btcF_block_header_is_valid(expected_genesis))
        return NULL;

    fd = open(path, O_RDWR | O_CREAT | O_EXCL | O_NOFOLLOW,
              S_IRUSR | S_IWUSR);
    if (fd >= 0) {
        created = true;
    } else if (errno == EEXIST) {
        fd = open(path, O_RDWR | O_NOFOLLOW);
    }
    if (fd < 0) return NULL;

    if (created) {
        if (!initialize_file(fd, expected_genesis)) {
            (void)close(fd);
            (void)unlink(path);
            return NULL;
        }
    }

    if (fstat(fd, &info) != 0 || !S_ISREG(info.st_mode) ||
        info.st_size < (off_t)(BTCN_HEADER_STORE_FILE_HEADER_SIZE +
                               BTCF_BLOCK_HEADER_V1_SIZE) ||
        !btcF_block_header_serialize(expected_genesis, expected_genesis_bytes,
                                     sizeof(expected_genesis_bytes)) ||
        !read_exact_at(fd, prefix, sizeof(prefix), 0) ||
        memcmp(prefix, BTCN_HEADER_STORE_MAGIC, 8u) != 0 ||
        get_u32_le(prefix + 8u) != BTCN_HEADER_STORE_VERSION ||
        get_u32_le(prefix + 12u) != BTCF_BLOCK_HEADER_V1_SIZE) {
        (void)close(fd);
        return NULL;
    }

    {
        off_t data_size = info.st_size -
            (off_t)BTCN_HEADER_STORE_FILE_HEADER_SIZE;
        off_t complete_size = data_size -
            (data_size % (off_t)BTCF_BLOCK_HEADER_V1_SIZE);
        if (complete_size != data_size) {
            off_t recovered_size =
                (off_t)BTCN_HEADER_STORE_FILE_HEADER_SIZE + complete_size;
            if (ftruncate(fd, recovered_size) != 0 || fsync(fd) != 0) {
                (void)close(fd);
                return NULL;
            }
        }
        count = (uint64_t)(complete_size /
            (off_t)BTCF_BLOCK_HEADER_V1_SIZE);
    }
    memset(&previous, 0, sizeof(previous));
    for (uint64_t index = 0u; index < count; ++index) {
        offset = (off_t)BTCN_HEADER_STORE_FILE_HEADER_SIZE +
                 (off_t)index * (off_t)BTCF_BLOCK_HEADER_V1_SIZE;
        if (!read_exact_at(fd, encoded, sizeof(encoded), offset) ||
            !btcF_block_header_deserialize(encoded, sizeof(encoded), &current) ||
            (index == 0u
                ? memcmp(encoded, expected_genesis_bytes,
                         sizeof(expected_genesis_bytes)) != 0
                : !btcF_block_header_extends(&previous, &current))) {
            (void)close(fd);
            return NULL;
        }
        previous = current;
    }

    store = (btcn_header_store *)calloc(1u, sizeof(*store));
    if (store == NULL) {
        (void)close(fd);
        return NULL;
    }
    store->fd = fd;
    store->count = count;
    store->tip = previous;
    return store;
}

void btcn_header_store_close(btcn_header_store *store)
{
    if (store == NULL) return;
    if (store->fd >= 0) (void)close(store->fd);
    memset(store, 0, sizeof(*store));
    free(store);
}

bool btcn_header_store_append(
    btcn_header_store *store, const btcF_block_header *header)
{
    uint8_t encoded[BTCF_BLOCK_HEADER_V1_SIZE];
    off_t expected_end;
    if (store == NULL || store->fd < 0 || header == NULL ||
        store->count == UINT64_MAX ||
        !btcF_block_header_extends(&store->tip, header) ||
        !btcF_block_header_serialize(header, encoded, sizeof(encoded)))
        return false;

    if (!header_index_offset(store->count, &expected_end) ||
        lseek(store->fd, expected_end, SEEK_SET) != expected_end)
        return false;
    if (!write_exact(store->fd, encoded, sizeof(encoded)) ||
        fsync(store->fd) != 0) {
        int saved_errno = errno;
        int rollback_result = ftruncate(store->fd, expected_end);
        int rollback_sync_result = fsync(store->fd);
        if (rollback_result != 0 || rollback_sync_result != 0)
            saved_errno = EIO;
        errno = saved_errno;
        return false;
    }

    store->tip = *header;
    ++store->count;
    return true;
}

bool btcn_header_store_append_batch(
    btcn_header_store *store, const btcF_block_header *headers, size_t count)
{
    uint8_t *encoded;
    btcF_block_header candidate_tip;
    size_t index, bytes_size;
    off_t expected_end;
    bool ok = false;

    if (store == NULL || store->fd < 0 || headers == NULL || count == 0u ||
        count > BTCN_HEADER_STORE_MAX_BATCH ||
        store->count > UINT64_MAX - (uint64_t)count ||
        count > SIZE_MAX / BTCF_BLOCK_HEADER_V1_SIZE)
        return false;

    bytes_size = count * BTCF_BLOCK_HEADER_V1_SIZE;
    encoded = (uint8_t *)malloc(bytes_size);
    if (encoded == NULL) return false;
    candidate_tip = store->tip;
    for (index = 0u; index < count; ++index) {
        if (!btcF_block_header_extends(&candidate_tip, &headers[index]) ||
            !btcF_block_header_serialize(&headers[index],
                encoded + index * BTCF_BLOCK_HEADER_V1_SIZE,
                BTCF_BLOCK_HEADER_V1_SIZE))
            goto done;
        candidate_tip = headers[index];
    }

    if (!header_index_offset(store->count, &expected_end) ||
        lseek(store->fd, expected_end, SEEK_SET) != expected_end)
        goto done;
    if (!write_exact(store->fd, encoded, bytes_size) || fsync(store->fd) != 0) {
        int saved_errno = errno;
        int rollback_result = ftruncate(store->fd, expected_end);
        int rollback_sync_result = fsync(store->fd);
        if (rollback_result != 0 || rollback_sync_result != 0)
            saved_errno = EIO;
        errno = saved_errno;
        goto done;
    }

    store->tip = candidate_tip;
    store->count += (uint64_t)count;
    ok = true;

done:
    OPENSSL_cleanse(encoded, bytes_size);
    free(encoded);
    return ok;
}

bool btcn_header_store_get(
    const btcn_header_store *store, uint64_t height,
    btcF_block_header *header)
{
    uint8_t encoded[BTCF_BLOCK_HEADER_V1_SIZE];
    off_t offset;
    if (store == NULL || header == NULL || height >= store->count ||
        !header_index_offset(height, &offset))
        return false;
    return read_exact_at(store->fd, encoded, sizeof(encoded), offset) &&
           btcF_block_header_deserialize(encoded, sizeof(encoded), header);
}

bool btcn_header_store_get_tip(
    const btcn_header_store *store, btcF_block_header *header)
{
    if (store == NULL || header == NULL || store->count == 0u) return false;
    *header = store->tip;
    return true;
}

uint64_t btcn_header_store_count(const btcn_header_store *store)
{
    return store == NULL ? 0u : store->count;
}
