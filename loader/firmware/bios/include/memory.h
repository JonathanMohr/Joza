#ifndef LOADER_MEMORY_H
#define LOADER_MEMORY_H


#include <types.h>


#ifdef __cplusplus
extern "C" {
#endif


typedef uint32_t MemoryRegion_Type;

#define MEMORYMAP_USABLE           ((MemoryRegion_Type)0)
#define MEMORYMAP_ACPI_RECLAIMABLE ((MemoryRegion_Type)1)
#define MEMORYMAP_ACPI_NVS         ((MemoryRegion_Type)2)
#define MEMORYMAP_FIRMWARE_RUNTIME ((MemoryRegion_Type)3)
#define MEMORYMAP_PERSISTENT       ((MemoryRegion_Type)4)

#define MEMORYMAP_BOOTLOADER       ((MemoryRegion_Type)5)
#define MEMORYMAP_KERNEL           ((MemoryRegion_Type)6)
#define MEMORYMAP_KERNEL_STACK     ((MemoryRegion_Type)7)

typedef struct MemoryRegion
{
    struct MemoryRegion* next;
    uphysptr_t start;
    uphysptr_t end;
    MemoryRegion_Type type;
} MemoryRegion;

typedef struct
{
    MemoryRegion* firstEntry;
    size_t entryCount;
} MemoryMap;


MemoryMap* MemoryMap_Get(void);


#ifdef __cplusplus
}
#endif

#endif
