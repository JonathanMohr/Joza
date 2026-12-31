#ifndef LOADER_CHARSETS_UNICODE_H
#define LOADER_CHARSETS_UNICODE_H


#include <types.h>


#ifdef __cplusplus
extern "C" {
#endif


typedef enum
{
    CHARSETS_UNICODE_ENDIANNESS_LITTLE,
    CHARSETS_UNICODE_ENDIANNESS_BIG,
    CHARSETS_UNICODE_ENDIANNESS_BOM_LITTLE,
    CHARSETS_UNICODE_ENDIANNESS_BOM_BIG,
    CHARSETS_UNICODE_ENDIANNESS_NATIVE
} PHX_Charsets_Unicode_Endianness;

size_t Charsets_Unicode_UTF8_Length(const char* src, size_t max_len);
int Charsets_Unicode_UTF8_CompareSimpleCaseInsensitive(const char* s1, size_t s1_len, const char* s2, size_t s2_len);

size_t Charsets_Unicode_UTF8_ToUTF16(const char* src, size_t src_len, void* dst, size_t max_dst_len, PHX_Charsets_Unicode_Endianness endianness);


size_t Charsets_Unicode_UTF16_Length(const void* src, size_t max_len);

size_t Charsets_Unicode_UTF16_ToUTF8(const void* src, size_t src_len, char* dst, size_t max_dst_len, PHX_Charsets_Unicode_Endianness endianness);


#ifdef __cplusplus
}
#endif

#endif
