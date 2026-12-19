#ifndef BTCN_ADDRESS_H
#define BTCN_ADDRESS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <openssl/sha.h>
#include <openssl/crypto.h>

/* BTCN v1 addresses: Bech32m, HRP "btcn", 32-byte SHA-256 key identifier. */
#define BTCN_ADDRESS_HRP "btcn"
#define BTCN_ADDRESS_DATA_SIZE 32u
#define BTCN_ADDRESS_MAX_LENGTH 64u

static inline uint32_t btcn_bech32_polymod(const uint8_t *values, size_t count)
{
    static const uint32_t gen[5] = {
        0x3b6a57b2u, 0x26508e6du, 0x1ea119fau, 0x3d4233ddu, 0x2a1462b3u
    };
    uint32_t chk = 1u;
    for (size_t i = 0; i < count; ++i) {
        uint8_t top = (uint8_t)(chk >> 25);
        chk = ((chk & 0x1ffffffu) << 5) ^ values[i];
        for (unsigned j = 0; j < 5; ++j)
            if ((top >> j) & 1u) chk ^= gen[j];
    }
    return chk;
}

static inline bool btcn_convert_bits(uint8_t *out, size_t out_cap, size_t *out_len,
    unsigned to_bits, const uint8_t *in, size_t in_len, unsigned from_bits,
    bool pad)
{
    uint32_t acc = 0;
    unsigned bits = 0;
    size_t n = 0;
    const uint32_t maxv = (1u << to_bits) - 1u;
    const uint32_t max_acc = (1u << (from_bits + to_bits - 1u)) - 1u;
    for (size_t i = 0; i < in_len; ++i) {
        if ((in[i] >> from_bits) != 0) return false;
        acc = ((acc << from_bits) | in[i]) & max_acc;
        bits += from_bits;
        while (bits >= to_bits) {
            bits -= to_bits;
            if (n >= out_cap) return false;
            out[n++] = (uint8_t)((acc >> bits) & maxv);
        }
    }
    if (pad) {
        if (bits && n >= out_cap) return false;
        if (bits) out[n++] = (uint8_t)((acc << (to_bits - bits)) & maxv);
    } else if (bits >= from_bits || ((acc << (to_bits - bits)) & maxv)) {
        return false;
    }
    *out_len = n;
    return true;
}

static inline bool btcn_address_from_public_key(const uint8_t *public_key_der,
    size_t public_key_size, char *address, size_t address_capacity)
{
    static const char charset[] = "qpzry9x8gf2tvdw0s3jn54khce6mua7l";
    if (!public_key_der || !public_key_size || !address) return false;
    uint8_t key_hash[32], data[52], expanded[90];
    if (!SHA256(public_key_der, public_key_size, key_hash)) return false;
    size_t data_len = 0;
    if (!btcn_convert_bits(data, sizeof(data), &data_len, 5, key_hash, 32, 8, true))
        return false;
    const char *hrp = BTCN_ADDRESS_HRP;
    size_t hrp_len = 4;
    size_t total = hrp_len + 1 + data_len + 6;
    if (total + 1 > address_capacity || total > sizeof(expanded)) return false;
    size_t p = 0;
    for (size_t i = 0; i < hrp_len; ++i) expanded[p++] = (uint8_t)(hrp[i] >> 5);
    expanded[p++] = 0;
    for (size_t i = 0; i < hrp_len; ++i) expanded[p++] = (uint8_t)(hrp[i] & 31);
    memcpy(expanded + p, data, data_len); p += data_len;
    memset(expanded + p, 0, 6); p += 6;
    uint32_t mod = btcn_bech32_polymod(expanded, p) ^ 0x2bc830a3u;
    for (unsigned i = 0; i < 6; ++i)
        expanded[p - 6 + i] = (uint8_t)((mod >> (5 * (5 - i))) & 31u);
    memcpy(address, hrp, hrp_len); address[hrp_len] = '1';
    for (size_t i = 0; i < data_len + 6; ++i)
        address[hrp_len + 1 + i] = charset[expanded[hrp_len * 2 + 1 + i]];
    address[total] = '\0';
    OPENSSL_cleanse(key_hash, sizeof(key_hash));
    return true;
}

static inline bool btcn_address_validate(const char *address)
{
    static const char charset[] = "qpzry9x8gf2tvdw0s3jn54khce6mua7l";
    if (!address) return false;
    size_t len = strlen(address);
    if (len < 8 || len > BTCN_ADDRESS_MAX_LENGTH || strncmp(address, "btcn1", 5))
        return false;
    uint8_t values[90], data[60], decoded[40];
    size_t n = 0, dlen = 0;
    for (size_t i = 5; i < len; ++i) {
        const char *p = strchr(charset, address[i]);
        if (!p) return false;
        data[n++] = (uint8_t)(p - charset);
    }
    values[0] = 3; values[1] = 3; values[2] = 3; values[3] = 3; values[4] = 0;\n    values[5] = 2; values[6] = 20; values[7] = 3; values[8] = 14;
    memcpy(values + 9, data, n);
    if (btcn_bech32_polymod(values, n + 9) != 0x2bc830a3u || n < 6)
        return false;
    if (!btcn_convert_bits(decoded, sizeof(decoded), &dlen, 8, data, n - 6, 5, false))
        return false;
    return dlen == BTCN_ADDRESS_DATA_SIZE;
}

#endif
