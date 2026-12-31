#include <print.h>

#include <interrupt.h>

bool Clear(void)
{
    Registers regs = {0};
    regs.eax = 0x0600; // AH = 06h; AL = 00h
    regs.ebx = 0x0700; // BH = 07h
    regs.ecx = 0x0000; // row 0, column 0
    regs.edx = 0x184F; // row 24, column 79
    BIOS_Interrupt(0x10, &regs);

    regs.eax = 0x0200; // AH = 02h
    regs.ebx = 0x0000; // BH = 00h
    regs.edx = 0x0000; // row 0, column 0
    BIOS_Interrupt(0x10, &regs);

    return true;
}

bool PutChar(char c)
{
    Registers regs = {0};
    regs.eax = 0x0E00 | (uint8_t)c; // AH = 0Eh, AL = character
    regs.ebx = 0x0007; // BH = 0, BL = 7
    BIOS_Interrupt(0x10, &regs);

    return true;
}

bool PutString(const char* str)
{
    // TODO: Maybe use AH = 13h
    Registers regs = {0};
    while (*str != '\0')
    {
        regs.eax = 0x0E00 | (uint8_t)*str; // AH = 0Eh, AL = character
        regs.ebx = 0x0007; // BH = 0, BL = 7
        BIOS_Interrupt(0x10, &regs);

        str++;
    }

    return true;
}

bool PutData(const void* data, size_t len)
{
    const uint8_t* d = data;

    Registers regs = {0};
    for (size_t i = 0; i < len; i++)
    {
        regs.eax = 0x0E00 | (uint8_t)d[len]; // AH = 0Eh, AL = character
        regs.ebx = 0x0007; // BH = 0, BL = 7
        BIOS_Interrupt(0x10, &regs);
    }

    return true;
}
