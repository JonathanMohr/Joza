#include <device.h>

#include <disk.h>

void Disk_Wrapper_Close(Disk_Device* device)
{
    Disk* disk = device->data;
    Disk_Close(disk);
}

Disk_SectorSize Disk_Wrapper_Read(Disk_Device* device, void* buffer, Disk_SectorSize sector, Disk_SectorSize count)
{
    Disk* disk = device->data;
    return Disk_Read(disk, buffer, sector, count);
}

struct Disk_Device_Operations Disk_Operations = {
    Disk_Wrapper_Close,
    Disk_Wrapper_Read
};

bool Create_Disk_Device(Disk_Device* out, Disk* disk)
{
    out->physicalSectorSize = disk->physicalSectorSize;
    out->sectorSize = disk->sectorSize;
    out->totalSectors = disk->totalSectors;

    out->operations = &Disk_Operations;
    out->data = disk;

    return true;
}
