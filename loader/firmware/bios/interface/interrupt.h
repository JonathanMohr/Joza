#ifndef LOADER_BIOS_INTERRUPT_H
#define LOADER_BIOS_INTERRUPT_H

#ifdef __cplusplus
extern "C" {
#endif


#include <types.h>


typedef struct
{
    uint32_t eax;
    uint32_t ebx;
    uint32_t ecx;
    uint32_t edx;
    uint32_t ebp;
    uint32_t esi;
    uint32_t edi;

    uint32_t eflags;

    uint16_t ds;
    uint16_t es;
    uint16_t fs;
    uint16_t gs;
} __attribute__((packed)) Registers;

void BIOS_Interrupt(uint8_t number, Registers* registers);

extern uint8_t real_mode_buffer_big[4608];
extern uint8_t real_mode_buffer[1024];


#ifdef __cplusplus
}
#endif

#endif
