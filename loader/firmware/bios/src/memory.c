#include "types.h"
#include <memory.h>

#include <interrupt.h>
#include <stack.h>

#include <bytes.h>
#include <keyword.h>


extern char __start[];
extern char __end[];


/*
    E820-Entry:
        u64 base_address
        u64 length
        u32 type
        u32 extended_attributes
*/

#define E820_BAS 0
#define E820_LEN 8
#define E820_TYP 16
#define E820_EXA 20

#define E820_TYPE_USABLE           1
#define E820_TYPE_RESERVED         2
#define E820_TYPE_ACPI_RECLAIMABLE 3
#define E820_TYPE_ACPI_NVS         4
#define E820_TYPE_UNUSABLE         5
#define E820_TYPE_DISABLED         6
#define E820_TYPE_PERSISTENT       7
#define E820_TYPE_UNACCEPTED       8

#define E820_RANK_UNKNOWN_TYPE 5
static int E820_Rank(uint32_t type)
{
    switch (type)
    {
        case E820_TYPE_USABLE:           return 1;
        case E820_TYPE_ACPI_RECLAIMABLE: return 2;
        case E820_TYPE_PERSISTENT:       return 3;
        case E820_TYPE_UNACCEPTED:       return 3;
        case E820_TYPE_ACPI_NVS:         return 4;
        default:                         return E820_RANK_UNKNOWN_TYPE;
        case E820_TYPE_RESERVED:         return 6;
        case E820_TYPE_DISABLED:         return 7;
        case E820_TYPE_UNUSABLE:         return 8;
    }
}


typedef enum
{
    E820_SUCCESS,
    E820_SUCCESS_EOC,
    E820_ERROR,
    E820_EOC
} E820_Result;

static E820_Result E820_Query(uint32_t* continuation, uint16_t address)
{
    memset((void*)(uintptr_t)address, 0, 20);

    Registers regs = {0};
    regs.eax = 0x0000E820; // EAX = 0000E820h
    regs.edx = 0x534D4150; // EDX = "SMAP"
    regs.ebx = *continuation;
    regs.ecx = 20;
    regs.es = 0;
    regs.edi = address;
    regs.eflags = BIOS_EFLAGS_CARRY;
    BIOS_Interrupt(0x15, &regs);

    if (regs.eflags & BIOS_EFLAGS_CARRY)
    {
        if (*continuation == 0)
            return E820_ERROR;
        return E820_EOC;
    }

    if (regs.eax != 0x534D4150 || regs.ecx < 20)
        return E820_ERROR;

    *continuation = regs.ebx;
    return *continuation ? E820_SUCCESS : E820_SUCCESS_EOC;
}


#define E820_MAX_ENTRIES ((sizeof(real_mode_buffer_big) - 24) / 36)
static MemoryRegion memoryRegions[2 * E820_MAX_ENTRIES + 3];
static MemoryMap memoryMap;

static MemoryMap* E820_GetMap(void)
{
    static_assert(E820_MAX_ENTRIES >= 128, "real_mode_buffer_big too small (< 4632) for at least 128 E820 entries");

    uint64_t* bounds = (void*)real_mode_buffer_big;
    uint8_t* entries = real_mode_buffer_big + E820_MAX_ENTRIES * 16 + 24;

    size_t entryIndex = 0;
    uint32_t continuation = 0;
    while (1)
    {
        if (entryIndex >= E820_MAX_ENTRIES)
            return NULL;

        // real_mode_buffer_big is located in the first 64 KiB
        uintptr_t address = (uintptr_t)entries + (uintptr_t)entryIndex * 20;

        E820_Result result = E820_Query(&continuation, (uint16_t)address);
        if (result == E820_ERROR)
            return NULL;
        if (result == E820_EOC)
            break;

        entryIndex++;

        if (result == E820_SUCCESS_EOC)
            break;
    }

    const size_t entryCount = entryIndex;
    if (entryCount == 0)
        return NULL;

    size_t boundCount = 0;
    bounds[boundCount++] = STACK_TOP;
    bounds[boundCount++] = (uintptr_t)__start;
    bounds[boundCount++] = (uintptr_t)__end;

    for (size_t i = 0; i < entryCount; i++)
    {
        const uint64_t base = Read_Le_u64(entries + i * 20 + E820_BAS);
        const uint64_t length = Read_Le_u64(entries + i * 20 + E820_LEN);
        if (length == 0)
            continue;

        bounds[boundCount++] = base;
        bounds[boundCount++] = (length > 0xFFFFFFFFFFFFFFFF - base) ? 0xFFFFFFFFFFFFFFFF : (base + length);
    }

    for (size_t i = 1; i < boundCount; i++)
    {
        const uint64_t value = bounds[i];
        size_t j = i;
        while (j > 0 && bounds[j - 1] > value)
        {
            bounds[j] = bounds[j - 1];
            j--;
        }
        bounds[j] = value;
    }

    size_t memoryRegionCount = 0;
    for (size_t i = 0; i + 1 < boundCount; i++)
    {
        const uint64_t raw_start = bounds[i];
        const uint64_t raw_end = bounds[i + 1];
        if (raw_start == raw_end)
            continue;

        const uphysptr_t start = (raw_start > UPHYSPTR_MAX) ? UPHYSPTR_MAX : (uphysptr_t)raw_start;
        const uphysptr_t end = (raw_end > UPHYSPTR_MAX) ? UPHYSPTR_MAX : (uphysptr_t)raw_end;

        if (start == end)
            continue;

        uint32_t type = 0;
        int rank = 0;
        for (size_t j = 0; j < entryCount; j++)
        {
            const uint8_t* entry = entries + j * 20;
            const uint64_t base = Read_Le_u64(entry + E820_BAS);
            const uint64_t length = Read_Le_u64(entry + E820_LEN);
            const uint64_t limit = (length > 0xFFFFFFFFFFFFFFFF - base) ? 0xFFFFFFFFFFFFFFFF : (base + length);

            if (base > raw_start || limit < raw_end)
                continue;

            const uint32_t entryType = Read_Le_u32(entry + E820_TYP);
            const int entryRank = E820_Rank(entryType);
            if (entryRank == rank && entryType != type)
            {
                type = E820_TYPE_RESERVED;
                rank = E820_Rank(E820_TYPE_RESERVED);
            }
            else if (entryRank > rank)
            {
                type = entryType;
                rank = entryRank;
            }
        }

        if (rank == 0)
            continue;


        MemoryRegion_Type regionType;
        switch (type)
        {
            case E820_TYPE_USABLE:           regionType = MEMORYMAP_USABLE;           break;
            case E820_TYPE_ACPI_RECLAIMABLE: regionType = MEMORYMAP_ACPI_RECLAIMABLE; break;
            case E820_TYPE_ACPI_NVS:         regionType = MEMORYMAP_ACPI_NVS;         break;
            case E820_TYPE_PERSISTENT:       regionType = MEMORYMAP_PERSISTENT;       break;
            case E820_TYPE_RESERVED: case E820_TYPE_UNUSABLE:
            case E820_TYPE_DISABLED: case E820_TYPE_UNACCEPTED:
            default:
                continue;
        }

        if (regionType == MEMORYMAP_USABLE && ((start >= (uintptr_t)__start && end <= (uintptr_t)__end) || end <= STACK_TOP))
            regionType = MEMORYMAP_BOOTLOADER;

        if (memoryRegionCount > 0 &&
            memoryRegions[memoryRegionCount - 1].start + memoryRegions[memoryRegionCount - 1].size == start &&
            memoryRegions[memoryRegionCount - 1].type == regionType)
        {
            memoryRegions[memoryRegionCount - 1].size += end - start;
            continue;
        }

        memoryRegions[memoryRegionCount].next = NULL;
        memoryRegions[memoryRegionCount].start = start;
        memoryRegions[memoryRegionCount].size = end - start;
        memoryRegions[memoryRegionCount].type = regionType;

        if (memoryRegionCount > 0)
            memoryRegions[memoryRegionCount - 1].next = &memoryRegions[memoryRegionCount];

        memoryRegionCount++;
    }

    memoryMap.firstEntry = (memoryRegionCount > 0) ? memoryRegions : NULL;
    memoryMap.entryCount = memoryRegionCount;

    return &memoryMap;
}


typedef struct
{
    uphysptr_t next; // 0 = end
    uphysptr_t count;
} Memory_Physical_FreeRegion;

static uphysptr_t firstFreeRegion;


static_assert(PAGE_SIZE >= sizeof(Memory_Physical_FreeRegion), "PAGE_SIZE too small (< sizeof Memory_Physical_FreeRegion)");

static bool Memory_Physical_Initialize(MemoryMap* map)
{
    // TODO: Check if paging is already activated

    uphysptr_t previous = 0;
    for (MemoryRegion* region = map->firstEntry; region; region = region->next)
    {
        if (region->type != MEMORYMAP_USABLE || region->start > UPHYSPTR_MAX - (PAGE_SIZE - 1))
            continue;

        uphysptr_t start = ((region->start + PAGE_SIZE - 1) / PAGE_SIZE) * PAGE_SIZE;
        if (start == 0)
            start = PAGE_SIZE;

        const uphysptr_t offset = start - region->start;
        if (region->size < offset)
            continue;

        const uphysptr_t count = (region->size - offset) / PAGE_SIZE;

        if (count == 0)
            continue;

        Memory_Physical_FreeRegion freeRegion = {
            0,
            count
        };
        memcpy((void*)(uintptr_t)start, &freeRegion, sizeof(Memory_Physical_FreeRegion));

        if (previous)
        {
            memcpy(&freeRegion, (void*)(uintptr_t)previous, sizeof(Memory_Physical_FreeRegion));
            freeRegion.next = start;
            memcpy((void*)(uintptr_t)previous, &freeRegion, sizeof(Memory_Physical_FreeRegion));
        }
        else
            firstFreeRegion = start;

        previous = start;
    }

    return previous ? true : false;
}


static MemoryMap* map;
bool Memory_Initialize(void)
{
    map = E820_GetMap();
    if (!map)
        return false;
    return Memory_Physical_Initialize(map);
}


static MemoryRegion* spareNodes;
static size_t spareNodeCount;

static_assert(PAGE_SIZE / sizeof(MemoryRegion) >= 2, "PAGE_SIZE too small (< 2 * sizeof MemoryRegion) for Map_SetType");
static bool Map_SetType(uphysptr_t address, uphysptr_t size, MemoryRegion_Type type)
{
    for (MemoryRegion* region = map->firstEntry; region; region = region->next)
    {
        if (region->type == type || address < region->start)
            continue;

        const uphysptr_t before = address - region->start;
        if (before >= region->size || size > region->size - before)
            continue;

        const uphysptr_t after = region->size - before - size;
        const size_t needed = (before != 0) + (after != 0);

        if (spareNodeCount < needed)
        {
            spareNodes = (void*)(uintptr_t)Memory_AllocatePages(1, PAGE_SIZE, MEMORYMAP_BOOTLOADER);
            if (!spareNodes)
            {
                spareNodeCount = 0;
                return false;
            }
            spareNodeCount = PAGE_SIZE / sizeof(MemoryRegion);
        }

        if (after)
        {
            MemoryRegion* node = spareNodes++;
            spareNodeCount--;
            *node = (MemoryRegion){region->next, address + size, after, region->type};
            region->next = node;
            map->entryCount++;
        }

        if (before)
        {
            MemoryRegion* node = spareNodes++;
            spareNodeCount--;
            *node = (MemoryRegion){region->next, address, size, type};
            region->size = before;
            region->next = node;
            map->entryCount++;
        }
        else
        {
            region->size = size;
            region->type = type;
        }

        return true;
    }

    return false;
}

static void Map_Merge(MemoryRegion_Type type)
{
    MemoryRegion* region = map->firstEntry;
    while (region && region->next)
    {
        MemoryRegion* next = region->next;
        if (region->type == type && next->type == type && region->start + region->size == next->start)
        {
            region->size += next->size;
            region->next = next->next;
            map->entryCount--;
        }
        else
            region = next;
    }
}


static inline Memory_Physical_FreeRegion Region_Read(uphysptr_t address)
{
    Memory_Physical_FreeRegion region;
    memcpy(&region, (void*)(uintptr_t)address, sizeof(Memory_Physical_FreeRegion));
    return region;
}

static void Region_Write(uphysptr_t address, Memory_Physical_FreeRegion region)
{
    memcpy((void*)(uintptr_t)address, &region, sizeof(Memory_Physical_FreeRegion));
}

uphysptr_t Memory_AllocatePages(size_t count, size_t alignment, MemoryRegion_Type type)
{
    if (count == 0)
        return 0;
    if (alignment < PAGE_SIZE)
        alignment = PAGE_SIZE;
    if (alignment % PAGE_SIZE != 0)
        return 0;

    uphysptr_t address = 0;
    uphysptr_t region = 0;
    uphysptr_t previous = 0;
    uphysptr_t last = 0;

    uphysptr_t current = firstFreeRegion;
    while (current)
    {
        const Memory_Physical_FreeRegion header = Region_Read(current);

        uphysptr_t usable = 0;
        if (current < MEMORY_HIGHER)
        {
            usable = (MEMORY_HIGHER - current) / PAGE_SIZE;
            if (usable > header.count)
                usable = header.count;
        }

        if (usable >= count)
        {
            const uphysptr_t atEnd = current + (usable - count) * PAGE_SIZE;
            const uphysptr_t offset = (alignment - current % alignment) % alignment;
            const bool fitsEnd = atEnd % alignment == 0;
            const bool fitsFront = offset == 0;

            if (fitsEnd || fitsFront)
            {
                address = fitsEnd ? atEnd : current;
                region = current;
                previous = last;
                break;
            }

            if (!address && offset / PAGE_SIZE <= usable - count)
            {
                address = current + offset;
                region = current;
                previous = last;
            }
        }

        last = current;
        current = header.next;
    }

    if (!address)
        return 0;

    const Memory_Physical_FreeRegion header = Region_Read(region);
    const uphysptr_t before = (address - region) / PAGE_SIZE;
    const uphysptr_t after = header.count - before - count;
    uphysptr_t next = header.next;

    if (after)
    {
        const uphysptr_t tail = address + count * PAGE_SIZE;
        Region_Write(tail, (Memory_Physical_FreeRegion){next, after});
        next = tail;
    }
    if (before)
    {
        Region_Write(region, (Memory_Physical_FreeRegion){next, before});
        next = region;
    }

    if (previous)
    {
        Memory_Physical_FreeRegion previousHeader = Region_Read(previous);
        previousHeader.next = next;
        Region_Write(previous, previousHeader);
    }
    else
        firstFreeRegion = next;

    if (type != MEMORYMAP_BOOTLOADER && !Map_SetType(address, count * PAGE_SIZE, type))
    {
        Memory_FreePages(address, count);
        return 0;
    }

    return address;
}

void Memory_FreePages(uphysptr_t address, size_t count)
{
    if (!address || count == 0)
        return;

    if (Map_SetType(address, count * PAGE_SIZE, MEMORYMAP_USABLE))
        Map_Merge(MEMORYMAP_USABLE);

    uphysptr_t previous = 0;
    uphysptr_t next = firstFreeRegion;
    while (next && next < address)
    {
        previous = next;
        next = Region_Read(next).next;
    }

    Memory_Physical_FreeRegion header = {next, count};
    if (next && address + count * PAGE_SIZE == next)
    {
        const Memory_Physical_FreeRegion successor = Region_Read(next);
        header.next = successor.next;
        header.count += successor.count;
    }

    if (!previous)
    {
        Region_Write(address, header);
        firstFreeRegion = address;
        return;
    }

    Memory_Physical_FreeRegion previousHeader = Region_Read(previous);
    if (previous + previousHeader.count * PAGE_SIZE == address)
    {
        previousHeader.count += header.count;
        previousHeader.next = header.next;
    }
    else
    {
        Region_Write(address, header);
        previousHeader.next = address;
    }

    Region_Write(previous, previousHeader);
}


uphysptr_t Memory_GetAddressLimit(void)
{
    uphysptr_t limit = 0;
    for (MemoryRegion* region = map->firstEntry; region; region = region->next)
    {
        const uphysptr_t end = region->start + region->size;
        if (end > limit)
            limit = end;
    }

    if (limit >= MEMORY_HIGHER)
        return MEMORY_HIGHER;

    return ((limit + PAGE_SIZE - 1) / PAGE_SIZE) * PAGE_SIZE;
}

MemoryMap* Memory_GetMap(void)
{
    size_t freeCount = 0;
    for (uphysptr_t current = firstFreeRegion; current; current = Region_Read(current).next)
        freeCount++;

    const size_t needed = 2 * freeCount;
    if (spareNodeCount < needed)
    {
        const size_t pages = (needed * sizeof(MemoryRegion) + PAGE_SIZE - 1) / PAGE_SIZE;
        spareNodes = (void*)(uintptr_t)Memory_AllocatePages(pages, PAGE_SIZE, MEMORYMAP_BOOTLOADER);
        if (!spareNodes)
        {
            spareNodeCount = 0;
            return NULL;
        }
        spareNodeCount = pages * PAGE_SIZE / sizeof(MemoryRegion);
    }

    uphysptr_t current = firstFreeRegion;
    MemoryRegion* region = map->firstEntry;
    while (region)
    {
        MemoryRegion* next = region->next;

        if (region->type == MEMORYMAP_USABLE)
        {
            uphysptr_t position = region->start;
            const uphysptr_t end = region->start + region->size;

            while (current && current < end)
            {
                const Memory_Physical_FreeRegion header = Region_Read(current);
                if (current > position)
                    Map_SetType(position, current - position, MEMORYMAP_BOOTLOADER);

                position = current + header.count * PAGE_SIZE;
                current = header.next;
            }

            if (position < end)
                Map_SetType(position, end - position, MEMORYMAP_BOOTLOADER);
        }

        region = next;
    }

    Map_Merge(MEMORYMAP_BOOTLOADER);
    return map;
}
