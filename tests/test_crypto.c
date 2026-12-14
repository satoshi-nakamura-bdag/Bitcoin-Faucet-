#include "btcF_crypto.h"

#include <stdio.h>
#include <string.h>

static int check_hex(
    const uint8_t *actual,
    size_t actual_size,
    const char *expected)
{
    static const char digits[] = "0123456789abcdef";
    size_t index;

    for (index = 0u; index < actual_size; ++index) {
        if (digits[actual[index] >> 4u] != expected[index * 2u] ||
            digits[actual[index] & 0x0fu] != expected[index * 2u + 1u]) {
            return 0;
        }
    }
    return expected[actual_size * 2u] == '\0';
}

int main(void)
{
    static const uint8_t seed[BTCF_CRYPTO_SEED_SIZE] = {
        0x9d,0x61,0xb1,0x9d,0xef,0xfd,0x5a,0x60,
        0xba,0x84,0x4a,0xf4,0x92,0xec,0x2c,0xc4,
        0x44,0x49,0xc5,0x69,0x7b,0x32,0x69,0x19,
        0x70,0x3b,0xac,0x03,0x1c,0xae,0x7f,0x60
    };
    static const uint8_t expected_public[BTCF_CRYPTO_PUBLIC_KEY_SIZE] = {
        0xd7,0x5a,0x98,0x01,0x82,0xb1,0x0a,0xb7,
        0xd5,0x4b,0xfe,0xd3,0xc9,0x64,0x07,0x3a,
        0x0e,0xe1,0x72,0xf3,0xda,0xa6,0x23,0x25,
        0xaf,0x02,0x1a,0x68,0xf7,0x07,0x51,0x1a
    };
    static const char expected_signature[] =
        "e5564300c360ac729086e2cc806e828a"
        "84877f1eb8e5d974d873e06522490155"
        "5fb8821590a33bacc61e39701cf9b46b"
        "d25bf5f0595bbe24655141438e7a100b";
    uint8_t public_key[BTCF_CRYPTO_PUBLIC_KEY_SIZE];
    uint8_t signature[BTCF_CRYPTO_SIGNATURE_SIZE];
    uint8_t altered_signature[BTCF_CRYPTO_SIGNATURE_SIZE];
    const uint8_t message[1] = {0u};

    if (!btcF_ed25519_public_key(seed, public_key) ||
        memcmp(public_key, expected_public, sizeof(public_key)) != 0) {
        (void)fprintf(stderr, "Ed25519 public key vector failed\n");
        return 1;
    }

    if (!btcF_ed25519_sign(seed, NULL, 0u, signature) ||
        !check_hex(signature, sizeof(signature), expected_signature)) {
        (void)fprintf(stderr, "Ed25519 signature vector failed\n");
        return 1;
    }

    if (!btcF_ed25519_verify(public_key, NULL, 0u, signature)) {
        (void)fprintf(stderr, "Ed25519 valid signature rejected\n");
        return 1;
    }

    if (btcF_ed25519_verify(public_key, message, sizeof(message), signature)) {
        (void)fprintf(stderr, "Ed25519 accepted altered message\n");
        return 1;
    }

    memcpy(altered_signature, signature, sizeof(signature));
    altered_signature[0] ^= 0x01u;
    if (btcF_ed25519_verify(public_key, NULL, 0u, altered_signature)) {
        (void)fprintf(stderr, "Ed25519 accepted altered signature\n");
        return 1;
    }

    if (btcF_ed25519_sign(NULL, NULL, 0u, signature) ||
        btcF_ed25519_verify(NULL, NULL, 0u, signature)) {
        (void)fprintf(stderr, "Ed25519 accepted null key\n");
        return 1;
    }

    (void)puts("All Ed25519 tests passed.");
    return 0;
}
