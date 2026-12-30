#include <base.h>

void* memmove(void* s1, const void* s2, size_t n)
{
    unsigned char* p1 = (unsigned char*)s1;
    const unsigned char* p2 = (const unsigned char*)s2;

    if (p1 < p2)
    {
        for (size_t i = 0; i < n; i++)
            p1[i] = p2[i];
    }
    else if (p1 > p2)
    {
        for (size_t i = n; i > 0; i--)
            p1[i - 1] = p2[i - 1];
    }

    return s1;
}
