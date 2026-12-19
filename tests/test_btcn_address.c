#include "btcn_address.h"
#include <assert.h>
#include <string.h>

int main(void)
{
    static const uint8_t public_key[] = {0x30,0x03,0x02,0x01,0x01};
    char address[BTCN_ADDRESS_MAX_LENGTH + 1];
    assert(btcn_address_from_public_key(public_key, sizeof(public_key),
        address, sizeof(address)));
    assert(strncmp(address, "btcn1", 5) == 0);
    assert(btcn_address_validate(address));
    size_t n = strlen(address);
    address[n - 1] = address[n - 1] == 'q' ? 'p' : 'q';
    assert(!btcn_address_validate(address));
    assert(!btcn_address_validate("bc1qqqqqq"));
    assert(!btcn_address_validate("BTCN1invalid"));
    return 0;
}
