#include <base.h>

void* memcpy(void* s1, const void* s2, size_t n)
{
    unsigned char* p1 = (unsigned char*)s1;
    const unsigned char* p2 = (const unsigned char*)s2;

    for (size_t i = 0; i < n; i++)
        p1[i] = p2[i];

    return s1;
}
