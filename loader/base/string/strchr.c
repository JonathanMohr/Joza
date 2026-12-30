#include <base.h>

char* strchr(const char* s, int c)
{
    const char ch = (char)c;
    size_t i;

    for (i = 0; s[i] != '\0'; i++)
    {
        if (s[i] == ch)
            return (char*)&s[i];
    }

    if (ch == '\0')
        return (char*)&s[i];

    return NULL;
}
