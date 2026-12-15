#include "btcn_bft_commit.h"

#define _POSIX_C_SOURCE 200809L
#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>

struct btcn_bft_commit_gate {
    uint8_t chain_id[32];
    btcF_block_header genesis;
    uint8_t genesis_hash[32];
    btcF_block_header tip;
    uint8_t tip_hash[32];
    btcF_bft_validator *validators;
    size_t validator_count;
};

static bool nonzero(const uint8_t *data, size_t size)
{
    size_t i;
    uint8_t value = 0u;
    for (i = 0u; i < size; ++i) value |= data[i];
    return value != 0u;
}

btcn_bft_commit_gate *btcn_bft_commit_gate_create(
    const uint8_t chain_id[32],
    const btcF_block_header *genesis_header,
    const btcF_bft_validator *validators,
    size_t validator_count)
{
    btcn_bft_commit_gate *gate;
    if (chain_id == NULL || genesis_header == NULL || validators == NULL ||
        !nonzero(chain_id, 32u) || validator_count == 0u ||
        validator_count > BTCF_BFT_MAX_VALIDATORS ||
        genesis_header->height != 0u ||
        !btcF_block_header_is_valid(genesis_header))
        return NULL;
    gate = (btcn_bft_commit_gate *)calloc(1u, sizeof(*gate));
    if (gate == NULL) return NULL;
    gate->validators = (btcF_bft_validator *)malloc(
        validator_count * sizeof(*gate->validators));
    if (gate->validators == NULL) {
        free(gate);
        return NULL;
    }
    memcpy(gate->chain_id, chain_id, 32u);
    memcpy(&gate->genesis, genesis_header, sizeof(gate->genesis));
    memcpy(&gate->tip, genesis_header, sizeof(gate->tip));
    memcpy(gate->validators, validators,
           validator_count * sizeof(*gate->validators));
    gate->validator_count = validator_count;
    if (!btcF_block_header_hash(&gate->tip, gate->tip_hash)) {
        free(gate->validators);
        free(gate);
        return NULL;
    }
    memcpy(gate->genesis_hash, gate->tip_hash, sizeof(gate->genesis_hash));
    return gate;
}

void btcn_bft_commit_gate_destroy(btcn_bft_commit_gate *gate)
{
    if (gate == NULL) return;
    if (gate->validators != NULL) {
        OPENSSL_cleanse(gate->validators,
                        gate->validator_count * sizeof(*gate->validators));
        free(gate->validators);
    }
    OPENSSL_cleanse(gate, sizeof(*gate));
    free(gate);
}

bool btcn_bft_commit_gate_verify_and_commit(
    btcn_bft_commit_gate *gate,
    const btcF_block_header *candidate,
    const btcF_bft_vote *votes,
    size_t vote_count)
{
    uint8_t candidate_hash[32];
    size_t i, required_votes;
    bool ok = false;

    if (gate == NULL || candidate == NULL || votes == NULL ||
        vote_count == 0u || !btcF_block_header_is_valid(candidate) ||
        !btcF_block_header_extends(&gate->tip, candidate) ||
        !btcF_block_header_hash(candidate, candidate_hash))
        return false;

    for (i = 0u; i < vote_count; ++i) {
        if (votes[i].step != BTCF_BFT_PRECOMMIT ||
            votes[i].height != candidate->height ||
            CRYPTO_memcmp(votes[i].chain_id, gate->chain_id, 32u) != 0 ||
            CRYPTO_memcmp(votes[i].block_id, candidate_hash, 32u) != 0)
            goto done;
    }

    required_votes = (gate->validator_count * 2u) / 3u + 1u;
    if (!btcF_bft_certificate_verify(
            votes, vote_count, gate->validators, gate->validator_count,
            required_votes))
        goto done;

    memcpy(&gate->tip, candidate, sizeof(gate->tip));
    memcpy(gate->tip_hash, candidate_hash, sizeof(gate->tip_hash));
    ok = true;

done:
    OPENSSL_cleanse(candidate_hash, sizeof(candidate_hash));
    return ok;
}


#define BTCN_BFT_SNAPSHOT_SIZE 288u
#define BTCN_BFT_SNAPSHOT_CHECKSUM_OFFSET 256u

static void put_u32_le(uint8_t *p, uint32_t value)
{
    p[0] = (uint8_t)value; p[1] = (uint8_t)(value >> 8u);
    p[2] = (uint8_t)(value >> 16u); p[3] = (uint8_t)(value >> 24u);
}

static uint32_t get_u32_le(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8u) |
           ((uint32_t)p[2] << 16u) | ((uint32_t)p[3] << 24u);
}

static bool sha256_once(const uint8_t *data, size_t size, uint8_t out[32])
{
    EVP_MD_CTX *ctx = EVP_MD_CTX_new();
    unsigned int length = 0u;
    bool ok = ctx != NULL &&
        EVP_DigestInit_ex(ctx, EVP_sha256(), NULL) == 1 &&
        EVP_DigestUpdate(ctx, data, size) == 1 &&
        EVP_DigestFinal_ex(ctx, out, &length) == 1 && length == 32u;
    EVP_MD_CTX_free(ctx);
    return ok;
}

static bool snapshot_checksum(const uint8_t *data, size_t size, uint8_t out[32])
{
    uint8_t first[32];
    bool ok = sha256_once(data, size, first) && sha256_once(first, sizeof(first), out);
    OPENSSL_cleanse(first, sizeof(first));
    return ok;
}

static bool validator_set_hash(const btcn_bft_commit_gate *gate, uint8_t out[32])
{
    EVP_MD_CTX *ctx = EVP_MD_CTX_new();
    unsigned int length = 0u;
    size_t i;
    static const uint8_t domain[] = "BTCN-BFT-VALIDATOR-SET-V1";
    bool ok = ctx != NULL &&
        EVP_DigestInit_ex(ctx, EVP_sha256(), NULL) == 1 &&
        EVP_DigestUpdate(ctx, domain, sizeof(domain) - 1u) == 1;
    for (i = 0u; ok && i < gate->validator_count; ++i) {
        ok = EVP_DigestUpdate(ctx, gate->validators[i].validator_id, 32u) == 1 &&
             EVP_DigestUpdate(ctx, gate->validators[i].public_key, 32u) == 1;
    }
    if (ok) ok = EVP_DigestFinal_ex(ctx, out, &length) == 1 && length == 32u;
    EVP_MD_CTX_free(ctx);
    return ok;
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

bool btcn_bft_commit_gate_save_snapshot(
    const btcn_bft_commit_gate *gate, const char *path)
{
    uint8_t data[BTCN_BFT_SNAPSHOT_SIZE];
    uint8_t validator_hash[32];
    uint8_t serialized_header[BTCF_BLOCK_HEADER_V1_SIZE];
    char *temporary_path;
    size_t path_length;
    int fd = -1;
    bool ok = false;

    if (gate == NULL || path == NULL || path[0] == '\0') return false;
    memset(data, 0, sizeof(data));
    if (!validator_set_hash(gate, validator_hash) ||
        !btcF_block_header_serialize(&gate->tip, serialized_header,
                                     sizeof(serialized_header)))
        goto done;
    memcpy(data, "BTCNBFT1", 8u);
    put_u32_le(data + 8u, 1u);
    memcpy(data + 12u, gate->chain_id, 32u);
    memcpy(data + 44u, gate->genesis_hash, 32u);
    memcpy(data + 76u, validator_hash, 32u);
    memcpy(data + 108u, serialized_header, sizeof(serialized_header));
    memcpy(data + 224u, gate->tip_hash, 32u);
    if (!snapshot_checksum(data, BTCN_BFT_SNAPSHOT_CHECKSUM_OFFSET,
                           data + BTCN_BFT_SNAPSHOT_CHECKSUM_OFFSET))
        goto done;

    path_length = strlen(path);
    if (path_length > SIZE_MAX - 32u) goto done;
    temporary_path = (char *)malloc(path_length + 32u);
    if (temporary_path == NULL) goto done;
    (void)snprintf(temporary_path, path_length + 32u, "%s.tmp.%ld",
                   path, (long)getpid());
    fd = open(temporary_path, O_WRONLY | O_CREAT | O_EXCL, S_IRUSR | S_IWUSR);
    if (fd >= 0 && write_all(fd, data, sizeof(data)) && fsync(fd) == 0 &&
        close(fd) == 0) {
        fd = -1;
        if (rename(temporary_path, path) == 0) ok = true;
    }
    if (fd >= 0) (void)close(fd);
    if (!ok) (void)unlink(temporary_path);
    free(temporary_path);

done:
    OPENSSL_cleanse(data, sizeof(data));
    OPENSSL_cleanse(validator_hash, sizeof(validator_hash));
    OPENSSL_cleanse(serialized_header, sizeof(serialized_header));
    return ok;
}

bool btcn_bft_commit_gate_load_snapshot(
    btcn_bft_commit_gate *gate, const char *path)
{
    uint8_t data[BTCN_BFT_SNAPSHOT_SIZE], expected_checksum[32];
    uint8_t validator_hash[32], calculated_tip_hash[32];
    btcF_block_header decoded;
    struct stat info;
    int fd = -1;
    size_t offset = 0u;
    bool ok = false;

    if (gate == NULL || path == NULL || path[0] == '\0') return false;
    fd = open(path, O_RDONLY);
    if (fd < 0 || fstat(fd, &info) != 0 ||
        !S_ISREG(info.st_mode) || info.st_size != (off_t)sizeof(data))
        goto done;
    while (offset < sizeof(data)) {
        ssize_t received = read(fd, data + offset, sizeof(data) - offset);
        if (received < 0 && errno == EINTR) continue;
        if (received <= 0) goto done;
        offset += (size_t)received;
    }
    if (memcmp(data, "BTCNBFT1", 8u) != 0 ||
        get_u32_le(data + 8u) != 1u ||
        CRYPTO_memcmp(data + 12u, gate->chain_id, 32u) != 0 ||
        CRYPTO_memcmp(data + 44u, gate->genesis_hash, 32u) != 0 ||
        !validator_set_hash(gate, validator_hash) ||
        CRYPTO_memcmp(data + 76u, validator_hash, 32u) != 0 ||
        !snapshot_checksum(data, BTCN_BFT_SNAPSHOT_CHECKSUM_OFFSET,
                           expected_checksum) ||
        CRYPTO_memcmp(data + BTCN_BFT_SNAPSHOT_CHECKSUM_OFFSET,
                      expected_checksum, 32u) != 0 ||
        !btcF_block_header_deserialize(data + 108u,
                                       BTCF_BLOCK_HEADER_V1_SIZE, &decoded) ||
        decoded.height < gate->genesis.height ||
        !btcF_block_header_hash(&decoded, calculated_tip_hash) ||
        CRYPTO_memcmp(data + 224u, calculated_tip_hash, 32u) != 0)
        goto done;
    if (decoded.height == 0u &&
        CRYPTO_memcmp(calculated_tip_hash, gate->genesis_hash, 32u) != 0)
        goto done;
    memcpy(&gate->tip, &decoded, sizeof(gate->tip));
    memcpy(gate->tip_hash, calculated_tip_hash, sizeof(gate->tip_hash));
    ok = true;

done:
    if (fd >= 0) (void)close(fd);
    OPENSSL_cleanse(data, sizeof(data));
    OPENSSL_cleanse(expected_checksum, sizeof(expected_checksum));
    OPENSSL_cleanse(validator_hash, sizeof(validator_hash));
    OPENSSL_cleanse(calculated_tip_hash, sizeof(calculated_tip_hash));
    OPENSSL_cleanse(&decoded, sizeof(decoded));
    return ok;
}

bool btcn_bft_commit_gate_get_tip(
    const btcn_bft_commit_gate *gate,
    btcF_block_header *tip,
    uint8_t tip_hash[32])
{
    if (gate == NULL || tip == NULL || tip_hash == NULL) return false;
    memcpy(tip, &gate->tip, sizeof(*tip));
    memcpy(tip_hash, gate->tip_hash, 32u);
    return true;
}
