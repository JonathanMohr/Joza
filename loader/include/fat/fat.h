#ifndef LOADER_FAT_FAT_H
#define LOADER_FAT_FAT_H


#include <bool.h>
#include <filesystem.h>


#ifdef __cplusplus
extern "C" {
#endif


typedef struct
{
    Disk_Device* usedDevice;
    uint32_t fatSector;
    uint32_t fatSize;

    uint32_t dataSector;
    uint32_t dataSize;

    uint32_t bytesPerCluster;
    uint32_t totalSectors;
    uint32_t totalClusters;

    union
    {
        struct
        {
            uint32_t rootDirCluster;
            uint16_t backupBootsector;
        } fat32;
        struct
        {
            uint32_t rootDirSector;
            uint16_t rootDirEntryCount;
        } fat12_16;
    } specific;

    uint16_t bytesPerSector;
    uint16_t sectorsPerCluster;
    uint16_t reservedSectors;

    uint16_t activeFat;

    uint8_t fatCount;
    
    bool readWithLFN;
    bool useDevice;
} FAT_Data;

typedef struct
{
    uint32_t currentCluster;
} FAT_File_Extra;


bool FAT_Open(Filesystem* out, Disk_Device* device, uint8_t* deviceBuffer);


void FAT_Close(Filesystem* fs);
bool FAT_GetRoot(Filesystem* fs, File* rootOut);
void FAT_CloseFile(Filesystem* fs, File* file);

bool FAT_Dir_GetEntryCount(Filesystem* fs, File* dir, File_Size* entryCountOut);
bool FAT_Dir_ReadEntry(Filesystem* fs, File* dir, File* entryOut);
bool FAT_Dir_LookupEntry(Filesystem* fs, File* dir, const char* name, File* entryOut);

File_Size FAT_File_Read(Filesystem* fs, File* file, void* buffer, File_Size size);
bool FAT_File_Seek(Filesystem* fs, File* file, File_Size pos);


#ifdef __cplusplus
}
#endif

#endif
