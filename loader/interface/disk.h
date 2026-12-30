#ifndef LOADER_DISK_H
#define LOADER_DISK_H


#include <bool.h>
#include <types.h>


#ifdef __cplusplus
extern "C" {
#endif


typedef uint64_t Disk_SectorSize;

typedef struct
{
    Disk_SectorSize physicalSectorSize;
    Disk_SectorSize sectorSize;
    Disk_SectorSize totalSectors;
} Disk;


extern Disk BootDisk;

bool Disk_Initialize(void);

void Disk_Close(Disk* disk);
Disk_SectorSize Disk_Read(Disk* disk, void* buffer, Disk_SectorSize sector, Disk_SectorSize count);


#ifdef __cplusplus
}
#endif

#endif
