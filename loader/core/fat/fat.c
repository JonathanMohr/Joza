#include <fat/fat.h>

struct Filesystem_Operations FAT_Operations = {
    FAT_Close,
    FAT_GetRoot,
    FAT_CloseFile,
    FAT_Dir_GetEntryCount,
    FAT_Dir_ReadEntry,
    FAT_Dir_LookupEntry,
    FAT_File_Read,
    FAT_File_Seek,
    false
};

bool FAT_Open(Filesystem* out, Disk_Device* device, uint8_t* deviceBuffer)
{
    (void)out;
    (void)device;
    (void)deviceBuffer;
    return false;
}
