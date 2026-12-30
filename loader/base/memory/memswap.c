#include <base.h>

void* memswap(void* s1, void* s2, size_t n)
{
    unsigned char* p1 = (unsigned char*)s1;
    unsigned char* p2 = (unsigned char*)s2;

    for (size_t i = 0; i < n; i++)
    {
        unsigned char tmp = p1[i];
        p1[i] = p2[i];
        p2[i] = tmp;
    }

    return s1;
}
