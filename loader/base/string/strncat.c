#include <base.h>

char* strncat(char* restrict s1, const char* restrict s2, size_t n)
{
    char* dst = s1;
    size_t i;

    while (*dst != '\0')
        dst++;

    for (i = 0; i < n && s2[i] != '\0'; i++)
        dst[i] = s2[i];
    dst[i] = '\0';

    return s1;
}
