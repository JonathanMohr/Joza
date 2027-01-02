#ifndef LOADER_FIRMWARE_TYPES_H
#define LOADER_FIRMWARE_TYPES_H

#ifdef __cplusplus
extern "C" {
#endif


typedef char int8_t;
typedef unsigned char uint8_t;

typedef short int16_t;
typedef unsigned short uint16_t;

typedef int int32_t;
typedef unsigned int uint32_t;

typedef long long int64_t;
typedef unsigned long long uint64_t;


#define SIZE_MAX 0xFFFFFFFFFFFFFFFF
typedef unsigned long size_t;

#define UINTPTR_MAX 0xFFFFFFFFFFFFFFFF
#define UVIRTPTR_MAX 0xFFFFFFFFFFFFFFFF
#define UPHYSPTR_MAX 0xFFFFFFFFFFFFFFFF
typedef unsigned long uintptr_t;
typedef unsigned long uvirtptr_t;
typedef unsigned long uphysptr_t;


#ifdef __cplusplus
}
#endif

#endif
