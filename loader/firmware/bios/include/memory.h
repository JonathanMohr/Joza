#ifndef LOADER_MEMORY_H
#define LOADER_MEMORY_H


#include <bool.h>
#include <types.h>


#ifdef __cplusplus
extern "C" {
#endif


typedef uint32_t MemoryMap_Type;
#define MEMORYMAP_FREE ((MemoryMap_Type)0)
// TODO: ...

typedef struct
{
    uphysptr_t start;
    uphysptr_t size;
    MemoryMap_Type type;
} MemoryMap_Entry;

typedef struct
{
    MemoryMap_Entry* entries;
    size_t entryCount;
} MemoryMap;


MemoryMap* MemoryMap_Get(void);


#ifdef __cplusplus
}
#endif

#endif
