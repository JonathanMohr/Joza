#include <base.h>

char* strrchr(const char* s, int c)
{
    const char ch = (char)c;
    const char* last = NULL;
    size_t i;

    for (i = 0; s[i] != '\0'; i++)
    {
        if (s[i] == ch)
            last = &s[i];
    }

    if (ch == '\0')
        return (char*)&s[i];

    return (char*)last;
}
