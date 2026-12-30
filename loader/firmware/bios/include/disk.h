#ifndef LOADER_DISK_H
#define LOADER_DISK_H


#include <bool.h>
#include <types.h>


#ifdef __cplusplus
extern "C" {
#endif


#define BIOS_DISK_FLAGS_EXTENSIONS 1
#define BIOS_DISK_FLAGS_LOCKING    2
#define BIOS_DISK_FLAGS_EDD        4


typedef uint64_t Disk_SectorSize;

typedef struct
{
    Disk_SectorSize physicalSectorSize;
    Disk_SectorSize sectorSize;
    Disk_SectorSize totalSectors;

    uint32_t cylinderCount;
    uint32_t headCount;
    uint32_t sectorsPerTrack;

    uint8_t disk;
    uint8_t flags;
} Disk;


extern Disk BootDisk;

bool Disk_Initialize(void);

void Disk_Close(Disk* disk);
Disk_SectorSize Disk_Read(Disk* disk, void* buffer, Disk_SectorSize sector, Disk_SectorSize count);


#ifdef __cplusplus
}
#endif

#endif
