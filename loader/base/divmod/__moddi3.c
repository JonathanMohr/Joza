#include "divmod.h"

int64_t __moddi3(int64_t n, int64_t d)
{
    uint64_t result = udivmod(uabs(n), uabs(d)).remainder;
    return (n < 0) ? (int64_t)-result : (int64_t)result;
}
