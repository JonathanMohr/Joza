#include <filesystem.h>

#include <memory.h>

#include <fat/fat.h>

bool Filesystem_Open(Filesystem* out, Disk_Device* device)
{
    if (device->sectorSize > SIZE_MAX)
        return false;

    uint8_t* deviceBuffer = malloc((size_t)device->sectorSize);
    bool result = false;

    if (FAT_Open(out, device, deviceBuffer))
        result = true;

    if (!result)
        free(deviceBuffer);

    return result;
}
