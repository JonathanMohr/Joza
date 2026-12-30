#include <base.h>

int strcmp(const char* s1, const char* s2)
{
    for (size_t i = 0; s1[i] != '\0' || s2[i] != '\0'; i++)
    {
        if (s1[i] != s2[i])
            return (int)(unsigned char)s1[i] - (int)(unsigned char)s2[i];
    }

    return 0;
}
