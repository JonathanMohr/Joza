#include <base.h>

char* strnrchr(const char* s, int c, size_t n)
{
    const char ch = (char)c;
    const char* last = NULL;
    size_t i;

    for (i = 0; i < n && s[i] != '\0'; i++)
    {
        if (s[i] == ch)
            last = &s[i];
    }

    if (i < n && ch == '\0')
        return (char*)&s[i];

    return (char*)last;
}
