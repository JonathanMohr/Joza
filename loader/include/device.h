#ifndef LOADER_DEVICE_H
#define LOADER_DEVICE_H


#include <bool.h>
#include <types.h>
#include <disk.h>


#ifdef __cplusplus
extern "C" {
#endif


typedef struct Disk_Device Disk_Device;

struct Disk_Device_Operations
{
    void (*close)(Disk_Device* device);

    Disk_SectorSize (*read)(Disk_Device* device, void* buffer, Disk_SectorSize sector, Disk_SectorSize count);
};

struct Disk_Device
{
    Disk_SectorSize physicalSectorSize;
    Disk_SectorSize sectorSize;
    Disk_SectorSize totalSectors;

    const struct Disk_Device_Operations* operations;
    void* data;
};

bool Create_Disk_Device(Disk_Device* out, Disk* disk);


#ifdef __cplusplus
}
#endif

#endif
