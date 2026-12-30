#include <base.h>

char* strnchr(const char* s, int c, size_t n)
{
    const char ch = (char)c;
    size_t i;

    for (i = 0; i < n && s[i] != '\0'; i++)
    {
        if (s[i] == ch)
            return (char*)&s[i];
    }

    if (i < n && ch == '\0')
        return (char*)&s[i];

    return NULL;
}
