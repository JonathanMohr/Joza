#ifndef LOADER_MEMORY_H
#define LOADER_MEMORY_H


#include <types.h>


#ifdef __cplusplus
extern "C" {
#endif


typedef uint32_t MemoryMap_Type;

#define MEMORYMAP_FREE             ((MemoryMap_Type)0)
#define MEMORYMAP_ACPI_RECLAIMABLE ((MemoryMap_Type)1)
#define MEMORYMAP_ACPI_NVS         ((MemoryMap_Type)2)
#define MEMORYMAP_FIRMWARE_RUNTIME ((MemoryMap_Type)3)
#define MEMORYMAP_PERSISTENT       ((MemoryMap_Type)4)

#define MEMORYMAP_BOOTLOADER       ((MemoryMap_Type)5)
#define MEMORYMAP_KERNEL           ((MemoryMap_Type)6)
#define MEMORYMAP_KERNEL_STACK     ((MemoryMap_Type)7)

typedef struct MemoryMap_Entry
{
    struct MemoryMap_Entry* next;
    uphysptr_t start;
    uphysptr_t end;
    MemoryMap_Type type;
} MemoryMap_Entry;

typedef struct
{
    MemoryMap_Entry* firstEntry;
    size_t entryCount;
} MemoryMap;


MemoryMap* MemoryMap_Get(void);


#ifdef __cplusplus
}
#endif

#endif
