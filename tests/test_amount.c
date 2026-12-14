#include "btcF_amount.h"
#include "btcF_supply.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    btcF_amount amount = UINT64_C(7);
    char text[BTCF_AMOUNT_MAX_TEXT_LENGTH + 1u];

    assert(btcF_amount_parse("0", &amount));
    assert(amount == UINT64_C(0));

    assert(btcF_amount_parse("1.25", &amount));
    assert(amount == UINT64_C(125000000));

    assert(btcF_amount_parse("21000000.00000000", &amount));
    assert(amount == BTCF_MAX_SUPPLY_UNITS);

    assert(!btcF_amount_parse("21000000.00000001", &amount));
    assert(!btcF_amount_parse("-1", &amount));
    assert(!btcF_amount_parse("+1", &amount));
    assert(!btcF_amount_parse(".5", &amount));
    assert(!btcF_amount_parse("1.", &amount));
    assert(!btcF_amount_parse("1.000000001", &amount));
    assert(!btcF_amount_parse("1x", &amount));
    assert(!btcF_amount_parse("", &amount));
    assert(!btcF_amount_parse(NULL, &amount));
    assert(!btcF_amount_parse("1", NULL));

    assert(btcF_amount_parse("0.00000001", &amount));
    assert(amount == UINT64_C(1));
    assert(btcF_amount_format(amount, text, sizeof(text)));
    assert(strcmp(text, "0.00000001") == 0);

    assert(btcF_amount_format(BTCF_MAX_SUPPLY_UNITS, text, sizeof(text)));
    assert(strcmp(text, "21000000.00000000") == 0);
    assert(!btcF_amount_format(BTCF_MAX_SUPPLY_UNITS + UINT64_C(1),
                               text, sizeof(text)));
    assert(!btcF_amount_format(amount, text, 2u));
    assert(!btcF_amount_format(amount, NULL, sizeof(text)));

    puts("BTCF amount tests passed.");
    return 0;
}
