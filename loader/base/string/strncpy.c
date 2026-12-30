#include <base.h>

char* strncpy(char* restrict s1, const char* restrict s2, size_t n)
{
    size_t i;
    for (i = 0; i < n && s2[i] != '\0'; i++)
        s1[i] = s2[i];

    while (i < n)
    {
        s1[i] = '\0';
        i++;
    }

    return s1;
}
