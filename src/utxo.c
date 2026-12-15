#define _POSIX_C_SOURCE 200809L
#include "btcF_utxo.h"
#include "btcF_supply.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <openssl/crypto.h>
#include <openssl/evp.h>

typedef struct btcF_utxo_entry {
    uint8_t txid[BTCF_UTXO_HASH_SIZE];
    uint32_t output_index;
    uint64_t amount;
    uint8_t *locking_data;
    size_t locking_data_size;
} btcF_utxo_entry;

struct btcF_utxo_ledger {
    btcF_utxo_entry *entries;
    size_t count;
    size_t capacity;
};

static size_t find_entry(const btcF_utxo_ledger *ledger,
                         const uint8_t txid[32], uint32_t output_index)
{
    size_t i;
    for (i = 0u; i < ledger->count; ++i) {
        if (ledger->entries[i].output_index == output_index &&
            memcmp(ledger->entries[i].txid, txid, 32u) == 0) return i;
    }
    return SIZE_MAX;
}

static bool reserve_entries(btcF_utxo_ledger *ledger, size_t required)
{
    btcF_utxo_entry *grown;
    size_t capacity;
    if (required <= ledger->capacity) return true;
    capacity = ledger->capacity == 0u ? 16u : ledger->capacity;
    while (capacity < required) {
        if (capacity > SIZE_MAX / 2u) { capacity = required; break; }
        capacity *= 2u;
    }
    if (capacity > SIZE_MAX / sizeof(*grown)) return false;
    grown = (btcF_utxo_entry *)realloc(ledger->entries, capacity * sizeof(*grown));
    if (grown == NULL) return false;
    ledger->entries = grown;
    ledger->capacity = capacity;
    return true;
}

btcF_utxo_ledger *btcF_utxo_ledger_create(void)
{
    return (btcF_utxo_ledger *)calloc(1u, sizeof(btcF_utxo_ledger));
}

void btcF_utxo_ledger_destroy(btcF_utxo_ledger *ledger)
{
    size_t i;
    if (ledger == NULL) return;
    for (i = 0u; i < ledger->count; ++i) free(ledger->entries[i].locking_data);
    free(ledger->entries);
    free(ledger);
}

bool btcF_utxo_ledger_add_output(btcF_utxo_ledger *ledger,
                                 const uint8_t txid[32], uint32_t output_index,
                                 uint64_t amount, const uint8_t *locking_data,
                                 size_t locking_data_size)
{
    uint8_t *copy = NULL;
    btcF_utxo_entry *entry;
    if (ledger == NULL || txid == NULL || amount == 0u ||
        amount > BTCF_MAX_SUPPLY_UNITS ||
        (locking_data == NULL && locking_data_size != 0u) ||
        find_entry(ledger, txid, output_index) != SIZE_MAX ||
        ledger->count == SIZE_MAX) return false;
    if (locking_data_size != 0u) {
        copy = (uint8_t *)malloc(locking_data_size);
        if (copy == NULL) return false;
        memcpy(copy, locking_data, locking_data_size);
    }
    if (!reserve_entries(ledger, ledger->count + 1u)) {
        free(copy);
        return false;
    }
    entry = &ledger->entries[ledger->count++];
    memset(entry, 0, sizeof(*entry));
    memcpy(entry->txid, txid, 32u);
    entry->output_index = output_index;
    entry->amount = amount;
    entry->locking_data = copy;
    entry->locking_data_size = locking_data_size;
    return true;
}

bool btcF_utxo_ledger_add(btcF_utxo_ledger *ledger,
                          const uint8_t txid[32], uint32_t output_index,
                          uint64_t amount)
{
    return btcF_utxo_ledger_add_output(ledger, txid, output_index, amount,
                                       NULL, 0u);
}

bool btcF_utxo_ledger_get(const btcF_utxo_ledger *ledger,
                          const uint8_t txid[32], uint32_t output_index,
                          uint64_t *amount)
{
    size_t index;
    if (ledger == NULL || txid == NULL || amount == NULL) return false;
    index = find_entry(ledger, txid, output_index);
    if (index == SIZE_MAX) return false;
    *amount = ledger->entries[index].amount;
    return true;
}

bool btcF_utxo_ledger_spend(btcF_utxo_ledger *ledger,
                            const uint8_t txid[32], uint32_t output_index)
{
    size_t index;
    if (ledger == NULL || txid == NULL) return false;
    index = find_entry(ledger, txid, output_index);
    if (index == SIZE_MAX) return false;
    free(ledger->entries[index].locking_data);
    --ledger->count;
    if (index != ledger->count) ledger->entries[index] = ledger->entries[ledger->count];
    return true;
}

bool btcF_utxo_ledger_apply_transaction(
    btcF_utxo_ledger *ledger, const btcF_transaction *tx,
    btcF_utxo_authorize_input_fn authorize_input, void *context,
    uint64_t *fee)
{
    uint64_t input_total = 0u, output_total = 0u;
    uint8_t txid[32];
    size_t i, required;
    uint8_t **script_copies = NULL;
    uint64_t local_fee;

    if (ledger == NULL || tx == NULL || authorize_input == NULL ||
        fee == NULL || !btcF_transaction_is_well_formed(tx) ||
        !btcF_transaction_id(tx, txid)) return false;

    for (i = 0u; i < tx->input_count; ++i) {
        size_t index = find_entry(ledger, tx->inputs[i].previous_txid,
                                  tx->inputs[i].previous_output_index);
        if (index == SIZE_MAX ||
            input_total > BTCF_MAX_SUPPLY_UNITS - ledger->entries[index].amount)
            return false;
        input_total += ledger->entries[index].amount;
        if (!authorize_input(tx, i, ledger->entries[index].amount,
                             ledger->entries[index].locking_data,
                             ledger->entries[index].locking_data_size, context))
            return false;
    }

    for (i = 0u; i < tx->output_count; ++i) {
        if (output_total > BTCF_MAX_SUPPLY_UNITS - tx->outputs[i].amount)
            return false;
        output_total += tx->outputs[i].amount;
        if (find_entry(ledger, txid, (uint32_t)i) != SIZE_MAX) return false;
    }
    if (output_total > input_total) return false;
    local_fee = input_total - output_total;

    if (tx->output_count > SIZE_MAX - ledger->count) return false;
    required = ledger->count + tx->output_count;
    script_copies = (uint8_t **)calloc(tx->output_count, sizeof(*script_copies));
    if (script_copies == NULL) return false;
    for (i = 0u; i < tx->output_count; ++i) {
        if (tx->outputs[i].locking_data_size != 0u) {
            script_copies[i] = (uint8_t *)malloc(tx->outputs[i].locking_data_size);
            if (script_copies[i] == NULL) {
                size_t j;
                for (j = 0u; j < tx->output_count; ++j) free(script_copies[j]);
                free(script_copies);
                return false;
            }
            memcpy(script_copies[i], tx->outputs[i].locking_data,
                   tx->outputs[i].locking_data_size);
        }
    }
    if (!reserve_entries(ledger, required)) {
        for (i = 0u; i < tx->output_count; ++i) free(script_copies[i]);
        free(script_copies);
        return false;
    }

    /* All validation and allocations have completed; mutations below cannot fail. */
    for (i = 0u; i < tx->input_count; ++i) {
        size_t index = find_entry(ledger, tx->inputs[i].previous_txid,
                                  tx->inputs[i].previous_output_index);
        free(ledger->entries[index].locking_data);
        --ledger->count;
        if (index != ledger->count) ledger->entries[index] = ledger->entries[ledger->count];
    }
    for (i = 0u; i < tx->output_count; ++i) {
        btcF_utxo_entry *entry = &ledger->entries[ledger->count++];
        memset(entry, 0, sizeof(*entry));
        memcpy(entry->txid, txid, 32u);
        entry->output_index = (uint32_t)i;
        entry->amount = tx->outputs[i].amount;
        entry->locking_data = script_copies[i];
        entry->locking_data_size = tx->outputs[i].locking_data_size;
        script_copies[i] = NULL;
    }
    free(script_copies);
    *fee = local_fee;
    return true;
}

size_t btcF_utxo_ledger_count(const btcF_utxo_ledger *ledger)
{
    return ledger == NULL ? 0u : ledger->count;
}

static btcF_utxo_ledger *clone_ledger(const btcF_utxo_ledger *source)
{
    btcF_utxo_ledger *copy;
    size_t i;

    if (source == NULL) return NULL;
    copy = btcF_utxo_ledger_create();
    if (copy == NULL) return NULL;
    if (!reserve_entries(copy, source->count)) {
        btcF_utxo_ledger_destroy(copy);
        return NULL;
    }
    for (i = 0u; i < source->count; ++i) {
        const btcF_utxo_entry *original = &source->entries[i];
        btcF_utxo_entry *entry = &copy->entries[copy->count];
        uint8_t *locking_copy = NULL;
        if (original->locking_data_size != 0u) {
            locking_copy = (uint8_t *)malloc(original->locking_data_size);
            if (locking_copy == NULL) {
                btcF_utxo_ledger_destroy(copy);
                return NULL;
            }
            memcpy(locking_copy, original->locking_data,
                   original->locking_data_size);
        }
        *entry = *original;
        entry->locking_data = locking_copy;
        ++copy->count;
    }
    return copy;
}

bool btcF_utxo_ledger_apply_block(
    btcF_utxo_ledger *ledger,
    const btcF_block_v1 *block,
    btcF_utxo_authorize_input_fn authorize_input,
    void *context,
    uint64_t *total_fees)
{
    btcF_utxo_ledger *staged;
    btcF_utxo_entry *old_entries;
    size_t old_count, old_capacity, i;
    uint64_t fees = 0u;

    if (ledger == NULL || block == NULL || authorize_input == NULL ||
        total_fees == NULL || !btcF_block_v1_is_well_formed(block))
        return false;

    staged = clone_ledger(ledger);
    if (staged == NULL) return false;

    for (i = 0u; i < block->transaction_count; ++i) {
        uint64_t transaction_fee = 0u;
        if (!btcF_utxo_ledger_apply_transaction(
                staged, &block->transactions[i], authorize_input,
                context, &transaction_fee) ||
            transaction_fee > BTCF_MAX_SUPPLY_UNITS - fees) {
            btcF_utxo_ledger_destroy(staged);
            return false;
        }
        fees += transaction_fee;
    }

    old_entries = ledger->entries;
    old_count = ledger->count;
    old_capacity = ledger->capacity;
    ledger->entries = staged->entries;
    ledger->count = staged->count;
    ledger->capacity = staged->capacity;
    staged->entries = old_entries;
    staged->count = old_count;
    staged->capacity = old_capacity;
    btcF_utxo_ledger_destroy(staged);
    *total_fees = fees;
    return true;
}


#define BTCF_UTXO_SNAPSHOT_HEADER_SIZE 16u
#define BTCF_UTXO_SNAPSHOT_CHECKSUM_SIZE 32u
#define BTCF_UTXO_SNAPSHOT_MAX_SIZE (64u * 1024u * 1024u)
#define BTCF_UTXO_SNAPSHOT_MAX_ENTRIES 1000000u

static const uint8_t snapshot_magic[8] = {
    'B', 'T', 'C', 'F', 'U', 'T', 'X', '1'
};

static void snapshot_write_u32(uint8_t *p, uint32_t value)
{
    size_t i;
    for (i = 0u; i < 4u; ++i) {
        p[i] = (uint8_t)(value & 0xffu);
        value >>= 8u;
    }
}

static void snapshot_write_u64(uint8_t *p, uint64_t value)
{
    size_t i;
    for (i = 0u; i < 8u; ++i) {
        p[i] = (uint8_t)(value & 0xffu);
        value >>= 8u;
    }
}

static uint32_t snapshot_read_u32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8u) |
           ((uint32_t)p[2] << 16u) | ((uint32_t)p[3] << 24u);
}

static uint64_t snapshot_read_u64(const uint8_t *p)
{
    uint64_t value = 0u;
    size_t i;
    for (i = 0u; i < 8u; ++i) value |= (uint64_t)p[i] << (8u * i);
    return value;
}

static bool snapshot_hash(const uint8_t *data, size_t size, uint8_t output[32])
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

static int compare_entry_pointers(const void *left, const void *right)
{
    const btcF_utxo_entry *a = *(const btcF_utxo_entry * const *)left;
    const btcF_utxo_entry *b = *(const btcF_utxo_entry * const *)right;
    int order = memcmp(a->txid, b->txid, 32u);
    if (order != 0) return order;
    if (a->output_index < b->output_index) return -1;
    if (a->output_index > b->output_index) return 1;
    return 0;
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

bool btcF_utxo_ledger_save_snapshot(const btcF_utxo_ledger *ledger,
                                    const char *path)
{
    const btcF_utxo_entry **ordered = NULL;
    uint8_t *buffer = NULL;
    uint8_t *cursor;
    uint8_t checksum[32];
    size_t total = BTCF_UTXO_SNAPSHOT_HEADER_SIZE +
                   BTCF_UTXO_SNAPSHOT_CHECKSUM_SIZE;
    size_t i, path_size;
    char *temporary_path = NULL;
    int fd = -1;
    bool ok = false;

    if (ledger == NULL || path == NULL || path[0] == '\0' ||
        ledger->count > BTCF_UTXO_SNAPSHOT_MAX_ENTRIES) return false;
    if (ledger->count > SIZE_MAX / sizeof(*ordered)) return false;
    if (ledger->count != 0u) {
        ordered = (const btcF_utxo_entry **)malloc(ledger->count * sizeof(*ordered));
        if (ordered == NULL) goto done;
        for (i = 0u; i < ledger->count; ++i) ordered[i] = &ledger->entries[i];
        qsort(ordered, ledger->count, sizeof(*ordered), compare_entry_pointers);
    }
    for (i = 0u; i < ledger->count; ++i) {
        size_t record_size;
        if (ordered[i]->locking_data_size > UINT32_MAX ||
            ordered[i]->locking_data_size > SIZE_MAX - 48u) goto done;
        record_size = 48u + ordered[i]->locking_data_size;
        if (record_size > BTCF_UTXO_SNAPSHOT_MAX_SIZE - total) goto done;
        total += record_size;
    }
    if (total > BTCF_UTXO_SNAPSHOT_MAX_SIZE) goto done;
    buffer = (uint8_t *)malloc(total);
    if (buffer == NULL) goto done;
    memcpy(buffer, snapshot_magic, sizeof(snapshot_magic));
    snapshot_write_u64(buffer + 8u, (uint64_t)ledger->count);
    cursor = buffer + BTCF_UTXO_SNAPSHOT_HEADER_SIZE;
    for (i = 0u; i < ledger->count; ++i) {
        const btcF_utxo_entry *entry = ordered[i];
        memcpy(cursor, entry->txid, 32u); cursor += 32u;
        snapshot_write_u32(cursor, entry->output_index); cursor += 4u;
        snapshot_write_u64(cursor, entry->amount); cursor += 8u;
        snapshot_write_u32(cursor, (uint32_t)entry->locking_data_size); cursor += 4u;
        if (entry->locking_data_size != 0u) {
            memcpy(cursor, entry->locking_data, entry->locking_data_size);
            cursor += entry->locking_data_size;
        }
    }
    if (!snapshot_hash(buffer, (size_t)(cursor - buffer), checksum)) goto done;
    memcpy(cursor, checksum, sizeof(checksum));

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
    if (buffer != NULL) {
        OPENSSL_cleanse(buffer, total);
        free(buffer);
    }
    OPENSSL_cleanse(checksum, sizeof(checksum));
    free(temporary_path);
    free(ordered);
    return ok;
}

btcF_utxo_ledger *btcF_utxo_ledger_load_snapshot(const char *path)
{
    FILE *file = NULL;
    long file_length = 0L;
    uint8_t *buffer = NULL;
    uint8_t checksum[32];
    btcF_utxo_ledger *ledger = NULL;
    size_t size, offset;
    uint64_t count, i;
    const uint8_t *previous_txid = NULL;
    uint32_t previous_index = 0u;

    if (path == NULL || path[0] == '\0') return NULL;
    file = fopen(path, "rb");
    if (file == NULL) return NULL;
    if (fseek(file, 0L, SEEK_END) != 0) goto fail;
    file_length = ftell(file);
    if (file_length < (long)(BTCF_UTXO_SNAPSHOT_HEADER_SIZE +
                            BTCF_UTXO_SNAPSHOT_CHECKSUM_SIZE) ||
        (unsigned long)file_length > BTCF_UTXO_SNAPSHOT_MAX_SIZE ||
        fseek(file, 0L, SEEK_SET) != 0) goto fail;
    size = (size_t)file_length;
    buffer = (uint8_t *)malloc(size);
    if (buffer == NULL || fread(buffer, 1u, size, file) != size ||
        fgetc(file) != EOF) goto fail;
    if (fclose(file) != 0) { file = NULL; goto fail; }
    file = NULL;

    if (memcmp(buffer, snapshot_magic, sizeof(snapshot_magic)) != 0 ||
        !snapshot_hash(buffer, size - BTCF_UTXO_SNAPSHOT_CHECKSUM_SIZE, checksum) ||
        CRYPTO_memcmp(checksum, buffer + size - BTCF_UTXO_SNAPSHOT_CHECKSUM_SIZE,
                      BTCF_UTXO_SNAPSHOT_CHECKSUM_SIZE) != 0) goto fail;
    count = snapshot_read_u64(buffer + 8u);
    if (count > BTCF_UTXO_SNAPSHOT_MAX_ENTRIES) goto fail;

    ledger = btcF_utxo_ledger_create();
    if (ledger == NULL) goto fail;
    offset = BTCF_UTXO_SNAPSHOT_HEADER_SIZE;
    for (i = 0u; i < count; ++i) {
        uint32_t output_index, script_size;
        uint64_t amount;
        const uint8_t *txid;
        size_t remaining = size - BTCF_UTXO_SNAPSHOT_CHECKSUM_SIZE - offset;
        if (remaining < 48u) goto fail;
        txid = buffer + offset; offset += 32u;
        output_index = snapshot_read_u32(buffer + offset); offset += 4u;
        amount = snapshot_read_u64(buffer + offset); offset += 8u;
        script_size = snapshot_read_u32(buffer + offset); offset += 4u;
        remaining = size - BTCF_UTXO_SNAPSHOT_CHECKSUM_SIZE - offset;
        if ((size_t)script_size > remaining ||
            (previous_txid != NULL &&
             (memcmp(previous_txid, txid, 32u) > 0 ||
              (memcmp(previous_txid, txid, 32u) == 0 &&
               previous_index >= output_index)))) goto fail;
        if (!btcF_utxo_ledger_add_output(ledger, txid, output_index, amount,
                                         buffer + offset, script_size)) goto fail;
        previous_txid = txid;
        previous_index = output_index;
        offset += script_size;
    }
    if (offset != size - BTCF_UTXO_SNAPSHOT_CHECKSUM_SIZE) goto fail;
    OPENSSL_cleanse(checksum, sizeof(checksum));
    OPENSSL_cleanse(buffer, size);
    free(buffer);
    return ledger;

fail:
    if (file != NULL) (void)fclose(file);
    if (ledger != NULL) btcF_utxo_ledger_destroy(ledger);
    if (buffer != NULL) {
        OPENSSL_cleanse(buffer, (size_t)(file_length > 0 ? file_length : 0));
        free(buffer);
    }
    OPENSSL_cleanse(checksum, sizeof(checksum));
    return NULL;
}

