#include <filesystem.h>

#include <memory.h>

#include <fat/fat.h>

bool Filesystem_Open(Filesystem* out, Disk_Device* device)
{
    if (device->sectorSize > SIZE_MAX)
        return false;

    bool result = false;

    if (FAT_Open(out, device))
        result = true;

    return result;
}
