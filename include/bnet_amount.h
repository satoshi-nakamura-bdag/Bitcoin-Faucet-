#ifndef BTCN_AMOUNT_H
#define BTCN_AMOUNT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef uint64_t btcn_amount;

#define BTCN_AMOUNT_MAX_TEXT_LENGTH 17u

/*
 * Parse a non-negative BTCN decimal amount into integer base units.
 * Input must contain at least one integer digit and may contain up to
 * eight fractional digits. Values above the protocol supply cap are rejected.
 */
bool btcn_amount_parse(const char *text, btcn_amount *amount);

/* Format an amount as a fixed eight-decimal BTCN string. */
bool btcn_amount_format(btcn_amount amount, char *buffer, size_t buffer_size);

#ifdef __cplusplus
}
#endif

#endif
