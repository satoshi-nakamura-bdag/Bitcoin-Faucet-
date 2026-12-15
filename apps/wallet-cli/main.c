#define _POSIX_C_SOURCE 200809L
#include "btcF_wallet.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>

#define BTCF_WALLET_CLI_VERSION "0.1.0"

static int parse_version(const char *text, uint8_t *value)
{
    char *end = NULL;
    unsigned long parsed;
    if (text == NULL || value == NULL || text[0] == '\0') return 0;
    errno = 0;
    parsed = strtoul(text, &end, 16);
    if (errno != 0 || end == text || *end != '\0' || parsed > 255ul)
        return 0;
    *value = (uint8_t)parsed;
    return 1;
}

static int read_secret(const char *prompt, char *buffer, size_t capacity,
                       size_t *length)
{
    struct termios old_state, new_state;
    size_t used = 0u;
    int ch, ok = 0;
    if (buffer == NULL || capacity < BTCF_WALLET_PASSPHRASE_MIN_SIZE + 1u ||
        length == NULL || !isatty(STDIN_FILENO) ||
        tcgetattr(STDIN_FILENO, &old_state) != 0) return 0;
    new_state = old_state;
    new_state.c_lflag &= (tcflag_t)~ECHO;
    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &new_state) != 0) return 0;
    (void)fprintf(stderr, "%s", prompt);
    (void)fflush(stderr);
    while ((ch = getchar()) != EOF && ch != '\n' && ch != '\r') {
        if (ch == 127 || ch == 8) {
            if (used > 0u) --used;
            continue;
        }
        if (used + 1u >= capacity) {
            while ((ch = getchar()) != EOF && ch != '\n' && ch != '\r') {}
            goto done;
        }
        buffer[used++] = (char)ch;
    }
    ok = ch != EOF && used >= BTCF_WALLET_PASSPHRASE_MIN_SIZE;
done:
    (void)tcsetattr(STDIN_FILENO, TCSAFLUSH, &old_state);
    (void)fputc('\n', stderr);
    if (!ok) {
        btcF_wallet_secure_clear(buffer, capacity);
        return 0;
    }
    buffer[used] = '\0';
    *length = used;
    return 1;
}

static void print_usage(const char *program)
{
    (void)fprintf(stderr,
        "BTCF Wallet CLI %s\n"
        "Usage:\n"
        "  %s create <wallet-file> <address-version-hex>\n"
        "  %s address <wallet-file> <address-version-hex>\n"
        "Network version bytes are explicit parameters and are not official\n"
        "BTCF Mainnet/Testnet settings until separately approved.\n",
        BTCF_WALLET_CLI_VERSION, program, program);
}

int main(int argc, char **argv)
{
    char passphrase[256] = {0};
    char confirmation[256] = {0};
    char address[BTCF_ADDRESS_BUFFER_SIZE] = {0};
    size_t passphrase_size = 0u, confirmation_size = 0u;
    uint8_t address_version = 0u;
    int result = EXIT_FAILURE;

    if (argc != 4 || !parse_version(argv[3], &address_version)) {
        print_usage(argv[0]);
        return EXIT_FAILURE;
    }

    if (strcmp(argv[1], "create") == 0) {
        if (!read_secret("New wallet passphrase (minimum 12 characters): ",
                         passphrase, sizeof(passphrase), &passphrase_size) ||
            !read_secret("Confirm passphrase: ", confirmation,
                         sizeof(confirmation), &confirmation_size) ||
            passphrase_size != confirmation_size ||
            memcmp(passphrase, confirmation, passphrase_size) != 0) {
            (void)fprintf(stderr, "Passphrase input or confirmation failed.\n");
            goto done;
        }
        if (!btcF_wallet_create_file(argv[2], passphrase, passphrase_size,
                                     address_version, address, sizeof(address))) {
            (void)fprintf(stderr, "Wallet creation failed. The file may already exist or the parameters may be invalid.\n");
            goto done;
        }
        (void)printf("BTCF wallet created.\nAddress: %s\n", address);
        (void)printf("Keep the wallet file and passphrase safe. WIF export is not performed.\n");
        result = EXIT_SUCCESS;
    } else if (strcmp(argv[1], "address") == 0) {
        if (!read_secret("Wallet passphrase: ", passphrase,
                         sizeof(passphrase), &passphrase_size)) {
            (void)fprintf(stderr, "Passphrase input failed.\n");
            goto done;
        }
        if (!btcF_wallet_get_address_file(argv[2], passphrase,
                                          passphrase_size, address_version,
                                          address, sizeof(address))) {
            (void)fprintf(stderr, "Unable to unlock wallet or derive address.\n");
            goto done;
        }
        (void)printf("Address: %s\n", address);
        result = EXIT_SUCCESS;
    } else {
        print_usage(argv[0]);
    }

done:
    btcF_wallet_secure_clear(passphrase, sizeof(passphrase));
    btcF_wallet_secure_clear(confirmation, sizeof(confirmation));
    btcF_wallet_secure_clear(address, sizeof(address));
    return result;
}
