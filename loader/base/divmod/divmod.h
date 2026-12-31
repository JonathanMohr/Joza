#ifndef LOADER_BASE_DIVMOD_H
#define LOADER_BASE_DIVMOD_H


#include <types.h>


#ifdef __cplusplus
extern "C" {
#endif


struct divmod_result
{
    uint64_t quotient;
    uint64_t remainder;
};

static inline struct divmod_result udivmod(uint64_t n, uint64_t d)
{
    uint64_t q = 0;
    uint64_t r = 0;

    for (int i = 63; i >= 0; i--)
    {
        uint64_t carry = r >> 63;
        r = (r << 1) | ((n >> i) & 1);
        if (carry || r >= d)
        {
            r -= d;
            q |= (uint64_t)1 << i;
        }
    }

    struct divmod_result result = {q, r};
    return result;
}

static inline uint64_t uabs(int64_t x)
{
    return (x < 0) ? -(uint64_t)x : (uint64_t)x;
}


#ifdef __cplusplus
}
#endif

#endif
