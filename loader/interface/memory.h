#ifndef LOADER_MEMORY_H
#define LOADER_MEMORY_H


#include <bool.h>
#include <types.h>


#ifdef __cplusplus
extern "C" {
#endif


#define PAGE_SIZE 4096
#define MEMORY_HIGHER 0xC0000000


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
    uphysptr_t size;
    MemoryRegion_Type type;
} MemoryRegion;

typedef struct
{
    MemoryRegion* firstEntry;
    size_t entryCount;
} MemoryMap;


bool Memory_Initialize(void);
uphysptr_t Memory_AllocatePages(size_t count, size_t alignment, MemoryRegion_Type type);
void Memory_FreePages(uphysptr_t address, size_t count);

uphysptr_t Memory_GetAddressLimit(void);
MemoryMap* Memory_GetMap(void); // Only called after Firmware_Exit


#define MEMORY_PAGING_WRITABLE   1
#define MEMORY_PAGING_EXECUTABLE 2

uphysptr_t Memory_Paging_CreateAddressSpace(void);
bool Memory_Paging_Map(uphysptr_t addressSpace, uphysptr_t physical, uvirtptr_t virtualAddress, uvirtptr_t pageCount, uint8_t flags);


#ifdef __cplusplus
}
#endif

#endif
