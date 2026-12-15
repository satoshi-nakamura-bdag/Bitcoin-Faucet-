#define _POSIX_C_SOURCE 200809L
#include "bnet_ponp_participation.h"

#include <openssl/crypto.h>
#include <openssl/evp.h>

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define BNET_PONP_PARTICIPATION_INITIAL_CAPACITY 16u
#define BNET_PONP_PARTICIPATION_MAX_RECORDS 1000000u
#define BNET_PONP_SNAPSHOT_HEADER_SIZE 16u
#define BNET_PONP_SNAPSHOT_RECORD_SIZE 137u
#define BNET_PONP_SNAPSHOT_CHECKSUM_SIZE 32u
#define BNET_PONP_SNAPSHOT_MAX_SIZE (160u * 1024u * 1024u)

static const uint8_t snapshot_magic[8] = {'B','T','C','F','P','O','F','1'};

typedef struct {
    uint8_t chain_id[32];
    uint8_t subject_id[32];
    uint8_t event_id[32];
    uint8_t nonce[32];
    uint64_t epoch;
    uint8_t role;
} participation_record;

struct bnet_ponp_participation_registry {
    participation_record *records;
    size_t count;
    size_t capacity;
};

static bool bytes_are_nonzero(const uint8_t *bytes, size_t size)
{
    uint8_t aggregate = 0u;
    size_t i;
    for (i = 0u; i < size; ++i) aggregate |= bytes[i];
    return aggregate != 0u;
}

static bool event_is_valid(const bnet_ponp_participation_event *event)
{
    return event != NULL &&
           bytes_are_nonzero(event->chain_id, 32u) &&
           bytes_are_nonzero(event->subject_id, 32u) &&
           bytes_are_nonzero(event->event_id, 32u) &&
           bytes_are_nonzero(event->nonce, 32u) &&
           (event->role == BNET_PONP_ROLE_PARTICIPANT ||
            event->role == BNET_PONP_ROLE_NETWORK_NODE) &&
           event->proof != NULL && event->proof_size != 0u &&
           event->proof_size <= BNET_PONP_PARTICIPATION_MAX_PROOF_SIZE;
}

static void write_u64(uint8_t *p, uint64_t value)
{
    size_t i;
    for (i = 0u; i < 8u; ++i) {
        p[i] = (uint8_t)(value & 0xffu);
        value >>= 8u;
    }
}

static uint64_t read_u64(const uint8_t *p)
{
    uint64_t value = 0u;
    size_t i;
    for (i = 0u; i < 8u; ++i) value |= (uint64_t)p[i] << (8u * i);
    return value;
}

static bool hash_snapshot(const uint8_t *data, size_t size, uint8_t output[32])
{
    uint8_t first[32];
    unsigned int first_size = 0u, final_size = 0u;
    EVP_MD_CTX *ctx = EVP_MD_CTX_new();
    bool ok = false;
    if (ctx != NULL &&
        EVP_DigestInit_ex(ctx, EVP_sha256(), NULL) == 1 &&
        EVP_DigestUpdate(ctx, data, size) == 1 &&
        EVP_DigestFinal_ex(ctx, first, &first_size) == 1 &&
        first_size == 32u &&
        EVP_DigestInit_ex(ctx, EVP_sha256(), NULL) == 1 &&
        EVP_DigestUpdate(ctx, first, first_size) == 1 &&
        EVP_DigestFinal_ex(ctx, output, &final_size) == 1 &&
        final_size == 32u) ok = true;
    OPENSSL_cleanse(first, sizeof(first));
    EVP_MD_CTX_free(ctx);
    return ok;
}

static bool same_scope(const participation_record *a,
                       const participation_record *b)
{
    return a->epoch == b->epoch &&
           CRYPTO_memcmp(a->chain_id, b->chain_id, 32u) == 0;
}

static bool record_matches(const participation_record *record,
                           const bnet_ponp_participation_event *event)
{
    bool scope = record->epoch == event->epoch &&
                 CRYPTO_memcmp(record->chain_id, event->chain_id, 32u) == 0;
    bool same_event = CRYPTO_memcmp(record->event_id, event->event_id, 32u) == 0;
    bool same_subject_nonce =
        CRYPTO_memcmp(record->subject_id, event->subject_id, 32u) == 0 &&
        CRYPTO_memcmp(record->nonce, event->nonce, 32u) == 0;
    return scope && (same_event || same_subject_nonce);
}

bnet_ponp_participation_registry *bnet_ponp_participation_registry_create(void)
{
    return (bnet_ponp_participation_registry *)calloc(
        1u, sizeof(bnet_ponp_participation_registry));
}

void bnet_ponp_participation_registry_destroy(
    bnet_ponp_participation_registry *registry)
{
    if (registry == NULL) return;
    if (registry->records != NULL) {
        OPENSSL_cleanse(registry->records,
                        registry->capacity * sizeof(*registry->records));
        free(registry->records);
    }
    OPENSSL_cleanse(registry, sizeof(*registry));
    free(registry);
}

bool bnet_ponp_participation_verify_and_record(
    bnet_ponp_participation_registry *registry,
    const bnet_ponp_participation_event *event,
    bnet_ponp_participation_verifier verifier,
    void *verifier_context)
{
    size_t i, new_capacity;
    participation_record *grown;
    if (registry == NULL || verifier == NULL || !event_is_valid(event))
        return false;
    for (i = 0u; i < registry->count; ++i)
        if (record_matches(&registry->records[i], event)) return false;
    if (registry->count >= BNET_PONP_PARTICIPATION_MAX_RECORDS) return false;
    if (!verifier(event, verifier_context)) return false;
    if (registry->count == registry->capacity) {
        new_capacity = registry->capacity == 0u
                           ? BNET_PONP_PARTICIPATION_INITIAL_CAPACITY
                           : registry->capacity * 2u;
        if (new_capacity > BNET_PONP_PARTICIPATION_MAX_RECORDS)
            new_capacity = BNET_PONP_PARTICIPATION_MAX_RECORDS;
        if (new_capacity > SIZE_MAX / sizeof(*registry->records)) return false;
        grown = (participation_record *)realloc(
            registry->records, new_capacity * sizeof(*registry->records));
        if (grown == NULL) return false;
        registry->records = grown;
        registry->capacity = new_capacity;
    }
    memcpy(registry->records[registry->count].chain_id, event->chain_id, 32u);
    memcpy(registry->records[registry->count].subject_id, event->subject_id, 32u);
    memcpy(registry->records[registry->count].event_id, event->event_id, 32u);
    memcpy(registry->records[registry->count].nonce, event->nonce, 32u);
    registry->records[registry->count].epoch = event->epoch;
    registry->records[registry->count].role = (uint8_t)event->role;
    ++registry->count;
    return true;
}

size_t bnet_ponp_participation_registry_count(
    const bnet_ponp_participation_registry *registry)
{
    return registry == NULL ? 0u : registry->count;
}

static int compare_records(const void *left, const void *right)
{
    const participation_record *a = (const participation_record *)left;
    const participation_record *b = (const participation_record *)right;
    int order = memcmp(a->chain_id, b->chain_id, 32u);
    if (order != 0) return order;
    if (a->epoch < b->epoch) return -1;
    if (a->epoch > b->epoch) return 1;
    order = memcmp(a->subject_id, b->subject_id, 32u);
    if (order != 0) return order;
    order = memcmp(a->nonce, b->nonce, 32u);
    if (order != 0) return order;
    return memcmp(a->event_id, b->event_id, 32u);
}

static int compare_event_keys(const void *left, const void *right)
{
    const participation_record *a = (const participation_record *)left;
    const participation_record *b = (const participation_record *)right;
    int order = memcmp(a->chain_id, b->chain_id, 32u);
    if (order != 0) return order;
    if (a->epoch < b->epoch) return -1;
    if (a->epoch > b->epoch) return 1;
    return memcmp(a->event_id, b->event_id, 32u);
}

static bool write_all(int fd, const uint8_t *data, size_t size)
{
    size_t offset = 0u;
    while (offset < size) {
        ssize_t written = write(fd, data + offset, size - offset);
        if (written < 0 && errno == EINTR) continue;
        if (written <= 0) return false;
        offset += (size_t)written;
    }
    return true;
}

bool bnet_ponp_participation_registry_save(
    const bnet_ponp_participation_registry *registry, const char *path)
{
    participation_record *ordered = NULL;
    uint8_t *buffer = NULL, checksum[32];
    char *temporary_path = NULL;
    size_t total, path_size, i, offset;
    int fd = -1;
    bool ok = false;
    if (registry == NULL || path == NULL || path[0] == '\0' ||
        registry->count > BNET_PONP_PARTICIPATION_MAX_RECORDS) return false;
    if (registry->count > (SIZE_MAX - BNET_PONP_SNAPSHOT_HEADER_SIZE -
                           BNET_PONP_SNAPSHOT_CHECKSUM_SIZE) /
                          BNET_PONP_SNAPSHOT_RECORD_SIZE) return false;
    total = BNET_PONP_SNAPSHOT_HEADER_SIZE +
            registry->count * BNET_PONP_SNAPSHOT_RECORD_SIZE +
            BNET_PONP_SNAPSHOT_CHECKSUM_SIZE;
    if (total > BNET_PONP_SNAPSHOT_MAX_SIZE) return false;
    if (registry->count != 0u) {
        ordered = (participation_record *)malloc(
            registry->count * sizeof(*ordered));
        if (ordered == NULL) goto done;
        memcpy(ordered, registry->records, registry->count * sizeof(*ordered));
        qsort(ordered, registry->count, sizeof(*ordered), compare_records);
    }
    buffer = (uint8_t *)malloc(total);
    if (buffer == NULL) goto done;
    memcpy(buffer, snapshot_magic, 8u);
    write_u64(buffer + 8u, (uint64_t)registry->count);
    offset = BNET_PONP_SNAPSHOT_HEADER_SIZE;
    for (i = 0u; i < registry->count; ++i) {
        memcpy(buffer + offset, ordered[i].chain_id, 32u); offset += 32u;
        memcpy(buffer + offset, ordered[i].subject_id, 32u); offset += 32u;
        memcpy(buffer + offset, ordered[i].event_id, 32u); offset += 32u;
        memcpy(buffer + offset, ordered[i].nonce, 32u); offset += 32u;
        write_u64(buffer + offset, ordered[i].epoch); offset += 8u;
        buffer[offset++] = ordered[i].role;
    }
    if (!hash_snapshot(buffer, offset, checksum)) goto done;
    memcpy(buffer + offset, checksum, 32u);
    path_size = strlen(path);
    if (path_size > SIZE_MAX - 12u) goto done;
    temporary_path = (char *)malloc(path_size + 12u);
    if (temporary_path == NULL) goto done;
    (void)snprintf(temporary_path, path_size + 12u, "%s.tmp.XXXXXX", path);
    fd = mkstemp(temporary_path);
    if (fd < 0) goto done;
    if (fchmod(fd, S_IRUSR | S_IWUSR) != 0 ||
        !write_all(fd, buffer, total) || fsync(fd) != 0) goto done;
    if (close(fd) != 0) { fd = -1; goto done; }
    fd = -1;
    if (rename(temporary_path, path) != 0) goto done;
    ok = true;
done:
    if (fd >= 0) (void)close(fd);
    if (!ok && temporary_path != NULL) (void)unlink(temporary_path);
    if (buffer != NULL) { OPENSSL_cleanse(buffer, total); free(buffer); }
    OPENSSL_cleanse(checksum, sizeof(checksum));
    free(temporary_path);
    free(ordered);
    return ok;
}

bnet_ponp_participation_registry *bnet_ponp_participation_registry_load(
    const char *path)
{
    FILE *file = NULL;
    long file_length = -1L;
    uint8_t *buffer = NULL, checksum[32];
    participation_record *event_keys = NULL;
    bnet_ponp_participation_registry *registry = NULL;
    size_t size, expected, offset, i;
    uint64_t count = 0u;
    if (path == NULL || path[0] == '\0') return NULL;
    file = fopen(path, "rb");
    if (file == NULL) return NULL;
    if (fseek(file, 0L, SEEK_END) != 0) goto fail;
    file_length = ftell(file);
    if (file_length < (long)(BNET_PONP_SNAPSHOT_HEADER_SIZE +
                             BNET_PONP_SNAPSHOT_CHECKSUM_SIZE) ||
        (unsigned long)file_length > BNET_PONP_SNAPSHOT_MAX_SIZE ||
        fseek(file, 0L, SEEK_SET) != 0) goto fail;
    size = (size_t)file_length;
    buffer = (uint8_t *)malloc(size);
    if (buffer == NULL || fread(buffer, 1u, size, file) != size ||
        fgetc(file) != EOF) goto fail;
    if (fclose(file) != 0) { file = NULL; goto fail; }
    file = NULL;
    if (memcmp(buffer, snapshot_magic, 8u) != 0 ||
        !hash_snapshot(buffer, size - 32u, checksum) ||
        CRYPTO_memcmp(checksum, buffer + size - 32u, 32u) != 0) goto fail;
    count = read_u64(buffer + 8u);
    if (count > BNET_PONP_PARTICIPATION_MAX_RECORDS ||
        count > (SIZE_MAX - 48u) / BNET_PONP_SNAPSHOT_RECORD_SIZE) goto fail;
    expected = BNET_PONP_SNAPSHOT_HEADER_SIZE +
               (size_t)count * BNET_PONP_SNAPSHOT_RECORD_SIZE +
               BNET_PONP_SNAPSHOT_CHECKSUM_SIZE;
    if (expected != size) goto fail;
    registry = bnet_ponp_participation_registry_create();
    if (registry == NULL) goto fail;
    if (count != 0u) {
        registry->records = (participation_record *)calloc(
            (size_t)count, sizeof(*registry->records));
        event_keys = (participation_record *)calloc(
            (size_t)count, sizeof(*event_keys));
        if (registry->records == NULL || event_keys == NULL) goto fail;
        registry->capacity = (size_t)count;
    }
    offset = BNET_PONP_SNAPSHOT_HEADER_SIZE;
    for (i = 0u; i < (size_t)count; ++i) {
        participation_record *record = &registry->records[i];
        memcpy(record->chain_id, buffer + offset, 32u); offset += 32u;
        memcpy(record->subject_id, buffer + offset, 32u); offset += 32u;
        memcpy(record->event_id, buffer + offset, 32u); offset += 32u;
        memcpy(record->nonce, buffer + offset, 32u); offset += 32u;
        record->epoch = read_u64(buffer + offset); offset += 8u;
        record->role = buffer[offset++];
        if (!bytes_are_nonzero(record->chain_id, 32u) ||
            !bytes_are_nonzero(record->subject_id, 32u) ||
            !bytes_are_nonzero(record->event_id, 32u) ||
            !bytes_are_nonzero(record->nonce, 32u) ||
            (record->role != BNET_PONP_ROLE_PARTICIPANT &&
             record->role != BNET_PONP_ROLE_NETWORK_NODE)) goto fail;
        if (i != 0u) {
            const participation_record *previous = &registry->records[i - 1u];
            if (compare_records(previous, record) >= 0) goto fail;
            if (same_scope(previous, record) &&
                CRYPTO_memcmp(previous->subject_id, record->subject_id, 32u) == 0 &&
                CRYPTO_memcmp(previous->nonce, record->nonce, 32u) == 0)
                goto fail;
        }
        event_keys[i] = *record;
    }
    if (count > 1u)
        qsort(event_keys, (size_t)count, sizeof(*event_keys), compare_event_keys);
    for (i = 1u; i < (size_t)count; ++i) {
        if (same_scope(&event_keys[i - 1u], &event_keys[i]) &&
            CRYPTO_memcmp(event_keys[i - 1u].event_id,
                          event_keys[i].event_id, 32u) == 0) goto fail;
    }
    registry->count = (size_t)count;
    OPENSSL_cleanse(event_keys, (size_t)count * sizeof(*event_keys));
    free(event_keys);
    OPENSSL_cleanse(checksum, sizeof(checksum));
    OPENSSL_cleanse(buffer, size);
    free(buffer);
    return registry;
fail:
    if (file != NULL) (void)fclose(file);
    if (event_keys != NULL) {
        OPENSSL_cleanse(event_keys, (size_t)(count <= BNET_PONP_PARTICIPATION_MAX_RECORDS ? count : 0u) *
                        sizeof(*event_keys));
        free(event_keys);
    }
    if (registry != NULL) bnet_ponp_participation_registry_destroy(registry);
    if (buffer != NULL) { OPENSSL_cleanse(buffer, (size_t)(file_length > 0 ? file_length : 0)); free(buffer); }
    OPENSSL_cleanse(checksum, sizeof(checksum));
    return NULL;
}
