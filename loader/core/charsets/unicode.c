#include <charsets/unicode.h>

#include <bool.h>


// TODO: Actually do those functions right


size_t Charsets_Unicode_UTF8_Length(const char* src, size_t max_len)
{
    size_t n = 0;
    while (n < max_len && src[n])
        n++;
    return n;
}

static uint8_t AsciiUpper(uint8_t c)
{
    return (c >= 'a' && c <= 'z') ? (uint8_t)(c - ('a' - 'A')) : c;
}

int Charsets_Unicode_UTF8_CompareSimpleCaseInsensitive(const char* s1, size_t s1_len, const char* s2, size_t s2_len)
{
    const size_t n = s1_len < s2_len ? s1_len : s2_len;

    for (size_t i = 0; i < n; i++)
    {
        const uint8_t c1 = AsciiUpper((uint8_t)s1[i]);
        const uint8_t c2 = AsciiUpper((uint8_t)s2[i]);

        if (c1 != c2)
            return c1 < c2 ? -1 : 1;
    }

    return (s1_len > s2_len) - (s1_len < s2_len);
}


size_t Charsets_Unicode_UTF8_ToUTF16(const char* src, size_t src_len, void* dst, size_t max_dst_len, PHX_Charsets_Unicode_Endianness endianness)
{
    const uint8_t* in = (const uint8_t*)src;
    uint8_t* out = dst;
    size_t pos = 0;
    size_t written = 0;

    const uint16_t probe = 1;
    const bool nativeBig = *(const uint8_t*)&probe == 0;

    const bool big =
        endianness == CHARSETS_UNICODE_ENDIANNESS_BIG ||
        endianness == CHARSETS_UNICODE_ENDIANNESS_BOM_BIG ||
        (endianness == CHARSETS_UNICODE_ENDIANNESS_NATIVE && nativeBig);

    const size_t lo = big ? 1 : 0;

    if ((endianness == CHARSETS_UNICODE_ENDIANNESS_BOM_LITTLE ||
         endianness == CHARSETS_UNICODE_ENDIANNESS_BOM_BIG) && max_dst_len > 0)
    {
        out[lo] = 0xFF;
        out[1 - lo] = 0xFE;
        written = 1;
    }

    while (pos < src_len)
    {
        const uint8_t b0 = in[pos];
        uint32_t cp = 0xFFFD, min = 0;
        size_t n = 0;

        if (b0 < 0x80)                cp = b0;
        else if ((b0 & 0xE0) == 0xC0) { cp = b0 & 0x1F; n = 1; min = 0x80; }
        else if ((b0 & 0xF0) == 0xE0) { cp = b0 & 0x0F; n = 2; min = 0x800; }
        else if ((b0 & 0xF8) == 0xF0) { cp = b0 & 0x07; n = 3; min = 0x10000; }

        size_t k = 0;
        while (k < n && pos + 1 + k < src_len && (in[pos + 1 + k] & 0xC0) == 0x80)
            cp = (cp << 6) | (in[pos + 1 + k++] & 0x3F);

        // abgeschnitten, überlang, Surrogat oder zu groß
        if (k != n || cp < min || cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF))
        {
            cp = 0xFFFD;
            n = 0;
        }

        uint16_t units[2] = { (uint16_t)cp, 0 };
        size_t count = 1;

        if (cp >= 0x10000)
        {
            units[0] = (uint16_t)(0xD800 | ((cp - 0x10000) >> 10));
            units[1] = (uint16_t)(0xDC00 | (cp & 0x3FF));
            count = 2;
        }

        if (max_dst_len - written < count)
            break;

        for (size_t u = 0; u < count; u++, written++)
        {
            out[written * 2 + lo] = (uint8_t)units[u];
            out[written * 2 + (1 - lo)] = (uint8_t)(units[u] >> 8);
        }

        pos += 1 + n;
    }

    return written;
}



size_t Charsets_Unicode_UTF16_Length(const void* src, size_t max_len)
{
    const uint8_t* in = (const uint8_t*)src;
    size_t len = 0;

    while (len < max_len && (in[len * 2] | in[len * 2 + 1]) != 0)
        len++;

    return len;
}


size_t Charsets_Unicode_UTF16_ToUTF8(const void* src, size_t src_len, char* dst, size_t max_dst_len, PHX_Charsets_Unicode_Endianness endianness)
{
    const uint8_t* in = (const uint8_t*)src;
    uint8_t* out = (uint8_t*)dst;
    size_t pos = 0;
    size_t written = 0;

    const uint16_t probe = 1;
    const bool nativeBig = *(const uint8_t*)&probe == 0;

    bool big =
        endianness == CHARSETS_UNICODE_ENDIANNESS_BIG ||
        endianness == CHARSETS_UNICODE_ENDIANNESS_BOM_BIG ||
        (endianness == CHARSETS_UNICODE_ENDIANNESS_NATIVE && nativeBig);

    if ((endianness == CHARSETS_UNICODE_ENDIANNESS_BOM_LITTLE ||
         endianness == CHARSETS_UNICODE_ENDIANNESS_BOM_BIG) && src_len > 0)
    {
        if (in[0] == 0xFF && in[1] == 0xFE)      { big = false; pos = 1; }
        else if (in[0] == 0xFE && in[1] == 0xFF) { big = true;  pos = 1; }
    }

    const size_t lo = big ? 1 : 0;

    while (pos < src_len)
    {
        uint32_t cp = in[pos * 2 + lo] | ((uint32_t)in[pos * 2 + (1 - lo)] << 8);
        size_t used = 1;

        if (cp >= 0xD800 && cp <= 0xDFFF)
        {
            uint32_t next = 0;
            if (pos + 1 < src_len)
                next = in[(pos + 1) * 2 + lo] | ((uint32_t)in[(pos + 1) * 2 + (1 - lo)] << 8);

            if (cp <= 0xDBFF && next >= 0xDC00 && next <= 0xDFFF)
            {
                cp = 0x10000 + ((cp - 0xD800) << 10) + (next - 0xDC00);
                used = 2;
            }
            else
                cp = 0xFFFD;
        }

        const size_t count = cp < 0x80 ? 1 : cp < 0x800 ? 2 : cp < 0x10000 ? 3 : 4;

        if (max_dst_len - written < count)
            break;

        if (count == 1)
            out[written++] = (uint8_t)cp;
        else
        {
            out[written++] = (uint8_t)((0xF00 >> count) | (cp >> (6 * (count - 1))));

            for (size_t k = count - 1; k > 0; k--)
                out[written++] = (uint8_t)(0x80 | ((cp >> (6 * (k - 1))) & 0x3F));
        }

        pos += used;
    }

    return written;
}
