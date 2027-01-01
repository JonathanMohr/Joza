#include <memory.h>

#include <interrupt.h>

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
#define E820_TYPE_BAD              5
#define E820_TYPE_DISABLED         6
#define E820_TYPE_PERSISTENT       7
#define E820_TYPE_UNACCEPTED       8


typedef enum
{
    E820_SUCCESS,
    E820_SUCCESS_EOC,
    E820_ERROR,
    E820_EOC
} E820_Result;

static E820_Result E820_Query(uint32_t* continuation, uint16_t address)
{
    static_assert(sizeof(real_mode_buffer) >= 20, "real_mode_buffer too small (< 20) to query E820 entry");

    memset(real_mode_buffer, 0, 20);

    Registers regs = {0};
    regs.eax = 0x0000E820; // EAX = 0000E820h
    regs.edx = 0x534D4150; // EDX = "SMAP"
    regs.ebx = *continuation;
    regs.ecx = 20;
    regs.es = 0;
    regs.edi = address;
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


MemoryMap* MemoryMap_Get(void)
{
    const size_t maxEntryCount = sizeof(real_mode_buffer_big) / 20;
    static_assert(sizeof(real_mode_buffer_big) / 20 >= 128, "real_mode_buffer_big too small (< 2560) for at least 128 E820 entries");

    size_t entryIndex = 0;
    uint32_t continuation = 0;
    while (1)
    {
        if (entryIndex >= maxEntryCount)
            return NULL;

        // real_mode_buffer_big is located in the first 64 KiB
        uintptr_t address = (uintptr_t)real_mode_buffer_big + (uintptr_t)entryIndex * 20;

        E820_Result result = E820_Query(&continuation, (uint16_t)address);
        if (result == E820_ERROR)
            return NULL;
        if (result == E820_EOC)
            break;

        entryIndex++;

        if (result == E820_SUCCESS_EOC)
            break;
    }

    // TODO
    return NULL;
}
