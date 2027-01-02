#ifndef LOADER_BIOS_PAGING_H
#define LOADER_BIOS_PAGING_H


#include <bool.h>
#include <types.h>


#ifdef __cplusplus
extern "C" {
#endif


#define MEMORY_PAGING_WRITABLE   1
#define MEMORY_PAGING_EXECUTABLE 2

uphysptr_t Memory_Paging_CreateAddressSpace(void);
bool Memory_Paging_Map(uphysptr_t addressSpace, uphysptr_t physical, uvirtptr_t virtualAddress, uvirtptr_t pageCount, uint8_t flags);


#ifdef __cplusplus
}
#endif

#endif
