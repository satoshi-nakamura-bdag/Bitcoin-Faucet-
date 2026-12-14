#ifndef BTCF_AMOUNT_H
#define BTCF_AMOUNT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef uint64_t btcF_amount;

#define BTCF_AMOUNT_MAX_TEXT_LENGTH 17u

/*
 * Parse a non-negative BTCF decimal amount into integer base units.
 * Input must contain at least one integer digit and may contain up to
 * eight fractional digits. Values above the protocol supply cap are rejected.
 */
bool btcF_amount_parse(const char *text, btcF_amount *amount);

/* Format an amount as a fixed eight-decimal BTCF string. */
bool btcF_amount_format(btcF_amount amount, char *buffer, size_t buffer_size);

#ifdef __cplusplus
}
#endif

#endif
