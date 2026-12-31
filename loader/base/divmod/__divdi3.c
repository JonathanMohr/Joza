#include "divmod.h"

int64_t __divdi3(int64_t n, int64_t d)
{
    uint64_t result = udivmod(uabs(n), uabs(d)).quotient;
    return ((n < 0) != (d < 0)) ? (int64_t)-result : (int64_t)result;
}
