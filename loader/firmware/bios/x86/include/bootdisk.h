#ifndef LOADER_BIOS_BOOTDISK_H
#define LOADER_BIOS_BOOTDISK_H

#ifdef __cplusplus
extern "C" {
#endif


#include <types.h>


extern uint8_t boot_drive;
extern uint8_t boot_drive_flags;
extern uint16_t boot_drive_sector_size;


#ifdef __cplusplus
}
#endif

#endif
