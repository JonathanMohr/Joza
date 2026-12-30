#ifndef LOADER_BYTES_H
#define LOADER_BYTES_H


#include <base.h>
#include <types.h>


#ifdef __cplusplus
extern "C" {
#endif



#define LOADER_UNSIGNED_RAW_READ_FUNCTION(bits) \
    static inline uint##bits##_t Raw_Read_u##bits(const void* ptr) \
    { \
        uint##bits##_t val; \
        memcpy(&val, ptr, bits / 8); \
        return val; \
    }

#define LOADER_UNSIGNED_RAW_WRITE_FUNCTION(bits) \
    static inline void Raw_Write_u##bits(void* ptr, uint##bits##_t val) \
    { \
        memcpy(ptr, &val, bits / 8); \
    }


LOADER_UNSIGNED_RAW_READ_FUNCTION(8)
LOADER_UNSIGNED_RAW_READ_FUNCTION(16)
LOADER_UNSIGNED_RAW_READ_FUNCTION(32)
LOADER_UNSIGNED_RAW_READ_FUNCTION(64)

LOADER_UNSIGNED_RAW_WRITE_FUNCTION(8)
LOADER_UNSIGNED_RAW_WRITE_FUNCTION(16)
LOADER_UNSIGNED_RAW_WRITE_FUNCTION(32)
LOADER_UNSIGNED_RAW_WRITE_FUNCTION(64)



#define LOADER_UNSIGNED_ENDIAN_STUFF(bits) \
    static inline uint##bits##_t Loader_Internal_Keep_u##bits(uint##bits##_t val) \
    { return val; } \
    static inline uint##bits##_t Loader_Internal_Swap_u##bits(uint##bits##_t val)

LOADER_UNSIGNED_ENDIAN_STUFF(8)
{
    return val;
}

LOADER_UNSIGNED_ENDIAN_STUFF(16)
{
    return ((val << 8) & 0xFF00) |
           ((val >> 8) & 0x00FF);
}

LOADER_UNSIGNED_ENDIAN_STUFF(32)
{
    return ((val << 24) & 0xFF000000) |
           ((val << 8)  & 0x00FF0000) |
           ((val >> 8)  & 0x0000FF00) |
           ((val >> 24) & 0x000000FF);
}

LOADER_UNSIGNED_ENDIAN_STUFF(64)
{
    return ((val << 56) & 0xFF00000000000000) |
           ((val << 40) & 0x00FF000000000000) |
           ((val << 24) & 0x0000FF0000000000) |
           ((val << 8)  & 0x000000FF00000000) |
           ((val >> 8)  & 0x00000000FF000000) |
           ((val >> 24) & 0x0000000000FF0000) |
           ((val >> 40) & 0x000000000000FF00) |
           ((val >> 56) & 0x00000000000000FF);
}

#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
#   define LOADER_INTERNAL_LE_FUNCTION Keep
#   define LOADER_INTERNAL_BE_FUNCTION Swap
#elif defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
#   define LOADER_INTERNAL_LE_FUNCTION Swap
#   define LOADER_INTERNAL_BE_FUNCTION Keep
#else
#   error "Cannot get endianness"
#endif

#define LOADER_INTERNAL_CONCAT_(a, b) a##b
#define LOADER_INTERNAL_CONCAT(a, b) LOADER_INTERNAL_CONCAT_(a, b)

#define LOADER_INTERNAL_GET_ENDIAN_FUNCTION(f, type) \
    LOADER_INTERNAL_CONCAT(Loader_Internal_, LOADER_INTERNAL_CONCAT(f, _##type))

#define Endian_Convert_u8_Le(val) LOADER_INTERNAL_GET_ENDIAN_FUNCTION(LOADER_INTERNAL_LE_FUNCTION, u8)(val)
#define Endian_Convert_u16_Le(val) LOADER_INTERNAL_GET_ENDIAN_FUNCTION(LOADER_INTERNAL_LE_FUNCTION, u16)(val)
#define Endian_Convert_u32_Le(val) LOADER_INTERNAL_GET_ENDIAN_FUNCTION(LOADER_INTERNAL_LE_FUNCTION, u32)(val)
#define Endian_Convert_u64_Le(val) LOADER_INTERNAL_GET_ENDIAN_FUNCTION(LOADER_INTERNAL_LE_FUNCTION, u64)(val)

#define Endian_Convert_u8_Be(val) LOADER_INTERNAL_GET_ENDIAN_FUNCTION(LOADER_INTERNAL_BE_FUNCTION, u8)(val)
#define Endian_Convert_u16_Be(val) LOADER_INTERNAL_GET_ENDIAN_FUNCTION(LOADER_INTERNAL_BE_FUNCTION, u16)(val)
#define Endian_Convert_u32_Be(val) LOADER_INTERNAL_GET_ENDIAN_FUNCTION(LOADER_INTERNAL_BE_FUNCTION, u32)(val)
#define Endian_Convert_u64_Be(val) LOADER_INTERNAL_GET_ENDIAN_FUNCTION(LOADER_INTERNAL_BE_FUNCTION, u64)(val)



#define LOADER_UNSIGNED_INTERNAL_READ_FUNCTION(endianness, bits) \
    static inline uint##bits##_t Read_##endianness##_u##bits(const void* ptr) \
    { \
        uint##bits##_t raw = Raw_Read_u##bits(ptr); \
        return Endian_Convert_u##bits##_##endianness(raw); \
    }

#define LOADER_UNSIGNED_INTERNAL_WRITE_FUNCTION(endianness, bits) \
    static inline void Write_##endianness##_u##bits(void* ptr, uint##bits##_t val) \
    { \
        uint##bits##_t raw = Endian_Convert_u##bits##_##endianness(val); \
        Raw_Write_u##bits(ptr, raw); \
    }


LOADER_UNSIGNED_INTERNAL_READ_FUNCTION(Le, 8)
LOADER_UNSIGNED_INTERNAL_READ_FUNCTION(Le, 16)
LOADER_UNSIGNED_INTERNAL_READ_FUNCTION(Le, 32)
LOADER_UNSIGNED_INTERNAL_READ_FUNCTION(Le, 64)

LOADER_UNSIGNED_INTERNAL_READ_FUNCTION(Be, 8)
LOADER_UNSIGNED_INTERNAL_READ_FUNCTION(Be, 16)
LOADER_UNSIGNED_INTERNAL_READ_FUNCTION(Be, 32)
LOADER_UNSIGNED_INTERNAL_READ_FUNCTION(Be, 64)


LOADER_UNSIGNED_INTERNAL_WRITE_FUNCTION(Le, 8)
LOADER_UNSIGNED_INTERNAL_WRITE_FUNCTION(Le, 16)
LOADER_UNSIGNED_INTERNAL_WRITE_FUNCTION(Le, 32)
LOADER_UNSIGNED_INTERNAL_WRITE_FUNCTION(Le, 64)

LOADER_UNSIGNED_INTERNAL_WRITE_FUNCTION(Be, 8)
LOADER_UNSIGNED_INTERNAL_WRITE_FUNCTION(Be, 16)
LOADER_UNSIGNED_INTERNAL_WRITE_FUNCTION(Be, 32)
LOADER_UNSIGNED_INTERNAL_WRITE_FUNCTION(Be, 64)



#ifdef __cplusplus
}
#endif

#endif
