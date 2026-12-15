#ifndef BNET_AMOUNT_H
#define BNET_AMOUNT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef uint64_t bnet_amount;

#define BNET_AMOUNT_MAX_TEXT_LENGTH 17u

/*
 * Parse a non-negative BNET decimal amount into integer base units.
 * Input must contain at least one integer digit and may contain up to
 * eight fractional digits. Values above the protocol supply cap are rejected.
 */
bool bnet_amount_parse(const char *text, bnet_amount *amount);

/* Format an amount as a fixed eight-decimal BNET string. */
bool bnet_amount_format(bnet_amount amount, char *buffer, size_t buffer_size);

#ifdef __cplusplus
}
#endif

#endif
