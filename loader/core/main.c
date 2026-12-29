#include <interrupt.h>

void BIOS_PrintString(const char* text)
{
    while (*text)
    {
        Registers regs = {0};

        regs.eax = 0x0E00 | (uint8_t)*text;
        regs.ebx = 0x0007;

        BIOS_Interrupt(0x10, &regs);
        text++;
    }
}

void main(void)
{
    BIOS_PrintString("Hello World from the Joza-Loader\r\n");

    for(;;);
}
