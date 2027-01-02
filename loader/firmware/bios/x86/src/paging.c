#include <paging.h>

#include <base.h>
#include <memory.h>

uphysptr_t Memory_Paging_CreateAddressSpace(void)
{
    uphysptr_t pageDirectory = Memory_AllocatePages(1, 1, MEMORYMAP_BOOTLOADER);
    if (!pageDirectory)
        return 0;

    memset((void*)(uintptr_t)pageDirectory, 0, PAGE_SIZE);
    return pageDirectory;
}

bool Memory_Paging_Map(uphysptr_t addressSpace, uphysptr_t physical, uvirtptr_t virtualAddress, uvirtptr_t pageCount, uint8_t flags)
{
    if (physical % PAGE_SIZE != 0 || virtualAddress % PAGE_SIZE != 0)
        return false;

    if (pageCount > (0xFFFFFFFF - physical) / PAGE_SIZE + 1 ||
        pageCount > (0xFFFFFFFF - virtualAddress) / PAGE_SIZE + 1)
        return false;

    uint32_t pFlags = 1; // PRESENT
    if (flags & MEMORY_PAGING_WRITABLE)
        pFlags |= 2; // WRITE

    for (uvirtptr_t i = 0; i < pageCount; i++)
    {
        const uint32_t dirIndex = virtualAddress >> 22;
        const uint32_t tableIndex = (virtualAddress >> 12) & 0x3FF;

        uint32_t* pageDirectory = (uint32_t*)(uintptr_t)addressSpace;

        uint32_t dirEntry = pageDirectory[dirIndex];

        if ((dirEntry & 1) == 0)
        {
            uphysptr_t newPageTable = Memory_AllocatePages(1, 1, MEMORYMAP_BOOTLOADER);
            if (!newPageTable)
                return false;

            memset((void*)(uintptr_t)newPageTable, 0, PAGE_SIZE);

            dirEntry = newPageTable | 3;
            pageDirectory[dirIndex] = dirEntry;
        }

        const uphysptr_t pageTablePhysical = dirEntry & ~0xFFFu;

        uint32_t* pageTable = (uint32_t*)(uintptr_t)pageTablePhysical;
        if (pageTable[tableIndex] & 1)
            return false;

        pageTable[tableIndex] = (physical & ~0xFFFu) | pFlags;

        physical += PAGE_SIZE;
        virtualAddress += PAGE_SIZE;
    }

    return true;
}
