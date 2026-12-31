#include "divmod.h"

uint64_t __udivdi3(uint64_t n, uint64_t d)
{
    return udivmod(n, d).quotient;
}
