#include "filesystem.h"
#include <fat/fat.h>

#include <base.h>
#include <bytes.h>
#include <keyword.h>
#include <transform.h>
#include <memory.h>

struct Filesystem_Operations FAT_Operations = {
    FAT_Close,
    FAT_GetRoot,
    FAT_CloseFile,
    FAT_Dir_GetEntryCount,
    FAT_Dir_Reset,
    FAT_Dir_ReadEntry,
    FAT_Dir_LookupEntry,
    FAT_File_Read,
    FAT_File_Seek,
    false
};


FAT_ClusterInfo FAT_Cluster(FAT_Data* data, uint32_t cluster)
{
    switch (data->version)
    {
        case FAT_12:
            if (cluster == 0x000)
                return FAT_CLUSTER_FREE;
            if (cluster == 0x001)
                return FAT_CLUSTER_ERROR;
            if (cluster <  0xFF7)
                return FAT_CLUSTER_NORMAL;
            if (cluster == 0xFF7)
                return FAT_CLUSTER_BAD;
            if (cluster <= 0xFFF)
                return FAT_CLUSTER_EOC;
            break;

        case FAT_16:
            if (cluster == 0x0000)
                return FAT_CLUSTER_FREE;
            if (cluster == 0x0001)
                return FAT_CLUSTER_ERROR;
            if (cluster <  0xFFF7)
                return FAT_CLUSTER_NORMAL;
            if (cluster == 0xFFF7)
                return FAT_CLUSTER_BAD;
            if (cluster <= 0xFFFF)
                return FAT_CLUSTER_EOC;
            break;

        case FAT_32:
            if (cluster == 0x00000000)
                return FAT_CLUSTER_FREE;
            if (cluster == 0x00000001)
                return FAT_CLUSTER_ERROR;
            if (cluster <  0x0FFFFFF7)
                return FAT_CLUSTER_NORMAL;
            if (cluster == 0x0FFFFFF7)
                return FAT_CLUSTER_BAD;
            if (cluster <= 0x0FFFFFFF)
                return FAT_CLUSTER_EOC;
            break;
    }

    return FAT_CLUSTER_ERROR;
}

bool FAT_ReadFAT(FAT_Data* data, uint32_t cluster, uint32_t* out)
{
    if (cluster >= data->totalClusters + 2)
        return false;

    uint64_t fatIndex;
    uint8_t entrySize;

    switch (data->version)
    {
        case FAT_12:
            fatIndex = (uint64_t)cluster * 3 / 2;
            entrySize = 2;
            break;

        case FAT_16:
            fatIndex = (uint64_t)cluster * 2;
            entrySize = 2;
            break;

        case FAT_32:
            fatIndex = (uint64_t)cluster * 4;
            entrySize = 4;
            break;
    }

    uint64_t fatStartSector = (uint64_t)data->fatSector;
    if (data->activeFat != FAT_ACTIVE_ALL)
        fatStartSector += (uint64_t)(data->fatSize / data->fatCount) * (uint64_t)data->activeFat;

    uint64_t currentSector = fatStartSector + fatIndex / (uint64_t)data->bytesPerSector;
    const uint16_t offsetInSector = (uint16_t)(fatIndex % (uint64_t)data->bytesPerSector);

    if (data->usedDevice->operations->read(data->usedDevice, data->buffer, currentSector, 1) != 1)
        return false;

    uint8_t entryBytes[4];
    for (uint8_t i = 0; i < entrySize; i++)
    {
        if (offsetInSector + i == data->bytesPerSector)
        {
            currentSector++;
            if (data->usedDevice->operations->read(data->usedDevice, data->buffer, currentSector, 1) != 1)
                return false;
        }
        entryBytes[i] = data->buffer[((uint32_t)offsetInSector + (uint32_t)i) % (uint32_t)data->bytesPerSector];
    }

    switch (data->version)
    {
        case FAT_12:
        {
            const uint16_t rawValue = Read_Le_u16(entryBytes);
            *out = ((cluster & 1) != 0) ? (rawValue >> 4) : (rawValue & 0x0FFF);
            break;
        }

        case FAT_16:
            *out = Read_Le_u16(entryBytes);
            break;

        case FAT_32:
            *out = Read_Le_u32(entryBytes) & 0x0FFFFFFF;
            break;
    }

    return true;
}


uint16_t FAT1X_ReadRootDirectoryEntries(FAT_Data* data, uint16_t index, uint16_t count, uint8_t* out)
{
    if (data->version == FAT_32)
        return 0;

    if (count == 0)
        return 0;

    if (index > data->specific.fat12_16.rootDirEntryCount)
        return 0;

    if (count > data->specific.fat12_16.rootDirEntryCount - index)
        count = data->specific.fat12_16.rootDirEntryCount - index;

    const uint32_t entriesPerSector = data->bytesPerSector / LOADER_FAT_DIRENT_SIZE;

    uint32_t sector = data->specific.fat12_16.rootDirSector + (index / entriesPerSector);
    uint32_t entryInSector = index % entriesPerSector;
    uint16_t remaining = count;
    
    while (remaining > 0)
    {
        uint32_t n = entriesPerSector - entryInSector;
        if (n > remaining)
            n = remaining;

        if (data->usedDevice->operations->read(data->usedDevice, data->buffer, sector, 1) != 1)
            break;

        memcpy(out, data->buffer + entryInSector * LOADER_FAT_DIRENT_SIZE, n * LOADER_FAT_DIRENT_SIZE);

        out += n * LOADER_FAT_DIRENT_SIZE;
        remaining -= n;
        entryInSector = 0;
        sector++;
    }

    return count - remaining;
}


void FAT_Close(Filesystem* fs)
{
    FAT_Data* data = fs->data;

    if (data->useDevice)
        data->usedDevice->operations->close(data->usedDevice);

    free(data->buffer);
    free(data);
}

bool FAT_GetRoot(Filesystem* fs, File* rootOut)
{
    FAT_Data* data = fs->data;

    FAT_File_Extra* extra = malloc(sizeof(FAT_File_Extra));
    if (!extra)
        return false;

    rootOut->extra = extra;
    rootOut->pos = 0;

    rootOut->size = 0;
    rootOut->type = FILE_TYPE_DIRECTORY;

    if (data->version == FAT_32)
    {
        extra->currentCluster = data->specific.fat32.rootDirCluster;
        extra->startCluster = data->specific.fat32.rootDirCluster;
        extra->is_fat12_16_root = false;
    }
    else
    {
        extra->currentCluster = 0;
        extra->startCluster = 0;
        extra->is_fat12_16_root = true;
    }

    return true;
}

void FAT_CloseFile(Filesystem* fs, File* file)
{
    (void)fs;
    FAT_File_Extra* extra = file->extra;
    free(extra);
}


static int isPowerOfTwo(uint16_t v) { return v && !(v & (v - 1)); }

static uint8_t bpb_buffer[512];
bool FAT_Open(Filesystem* out, Disk_Device* device)
{
    FAT_Data* data = malloc(sizeof(FAT_Data));
    if (!data)
        return false;

    const Disk_SectorSize sectorsForBPB = (512 + device->sectorSize - 1) / device->sectorSize;
    
    uint8_t* sectorBuffer = bpb_buffer;
    if (sectorsForBPB * device->sectorSize > sizeof(bpb_buffer))
    {
        sectorBuffer = malloc((size_t)sectorsForBPB * (size_t)device->sectorSize);
        if (!sectorBuffer)
        {
            free(data);
            return false;
        }
    }

    bool found = false;
    for (int try = 0; try < 2; try++)
    {
        if (device->operations->read(device, sectorBuffer, (try == 0) ? 0 : 6, sectorsForBPB) != sectorsForBPB)
        {
            if (sectorsForBPB * device->sectorSize > sizeof(bpb_buffer))
                free(sectorBuffer);
            free(data);
            return false;
        }

        const uint16_t bytesPerSector = Read_Le_u16(sectorBuffer + LOADER_FAT_HEADER_BPS);
        const uint8_t sectorsPerCluster = Read_Le_u8(sectorBuffer + LOADER_FAT_HEADER_SPC);
        const uint16_t reservedSectors = Read_Le_u16(sectorBuffer + LOADER_FAT_HEADER_RES);

        const uint8_t fatCount = Read_Le_u8(sectorBuffer + LOADER_FAT_HEADER_FAC);
        const uint16_t rootDirEntryCount = Read_Le_u16(sectorBuffer + LOADER_FAT_HEADER_RDC);
        
        const uint16_t totalSectors16 = Read_Le_u16(sectorBuffer + LOADER_FAT_HEADER_TOS);
        const uint32_t totalSectors = totalSectors16 ? totalSectors16 : Read_Le_u32(sectorBuffer + LOADER_FAT_HEADER_LTS);

        const uint16_t fatSize16 = Read_Le_u16(sectorBuffer + LOADER_FAT_HEADER_FAS);
        const uint32_t fatSize = fatSize16 ? fatSize16 : Read_Le_u32(sectorBuffer + LOADER_FAT32_HEADER_FAS32);

        const uint16_t signature = Read_Le_u16(sectorBuffer + 510);

        if (signature != LOADER_FAT_SIGNATURE)
            continue;

        if (bytesPerSector != 512 && bytesPerSector != 1024 &&
            bytesPerSector != 2048 && bytesPerSector != 4096)
            continue;

        if (!isPowerOfTwo(sectorsPerCluster) || sectorsPerCluster > 128)
            continue;

        if (fatSize == 0 || totalSectors == 0 || fatCount == 0 || reservedSectors == 0 || reservedSectors >= totalSectors)
            continue;

        const uint64_t fatSectors64 = (uint64_t)fatCount * (uint64_t)fatSize;
        if (fatSectors64 >= (uint64_t)totalSectors - (uint64_t)reservedSectors)
            continue;
        const uint32_t fatSectors = (uint32_t)fatSectors64;

        const uint32_t rootDirEntryStart = (uint32_t)reservedSectors + fatSectors;
        const uint32_t rootDirSectors = (((uint32_t)rootDirEntryCount * 32) + (uint32_t)(bytesPerSector - 1)) / (uint32_t)bytesPerSector;
        
        const uint64_t nonDataSectors64 = (uint64_t)rootDirEntryStart + (uint64_t)rootDirSectors;
        if (nonDataSectors64 >= (uint64_t)totalSectors)
            continue;
        const uint32_t nonDataSectors = (uint32_t)nonDataSectors64;

        const uint32_t dataSectors = totalSectors - nonDataSectors;
        const uint32_t dataClusters = dataSectors / (uint32_t)sectorsPerCluster;
        if (dataClusters == 0)
            continue;


        uint32_t bootSignature;
        uint32_t volumeID;
        (void)bootSignature;    // TODO
        (void)volumeID;         // TODO


        FAT_Version version;
        if (fatSize16 != 0)
        {
            // No backup bootsector with FAT12/FAT16
            if (try == 1)
                continue;

            if (rootDirEntryCount == 0)
                continue;

            if (dataClusters <= 4084)
                version = FAT_12;
            else
                version = FAT_16;

            bootSignature = Read_Le_u8(sectorBuffer + LOADER_FAT1X_HEADER_BOS);
            volumeID = Read_Le_u32(sectorBuffer + LOADER_FAT1X_HEADER_EXTSTART);
        }
        else
        {
            const uint16_t fsVersion = Read_Le_u16(sectorBuffer + LOADER_FAT32_HEADER_FSV);
            const uint16_t backupBootsector = Read_Le_u16(sectorBuffer + LOADER_FAT32_HEADER_BBS);

            if (fsVersion != 0)
                continue;

            if (backupBootsector != 0 && (uint32_t)backupBootsector + 3 > (uint32_t)reservedSectors)
                continue;

            if (rootDirEntryCount != 0)
                continue;

            version = FAT_32;

            bootSignature = Read_Le_u8(sectorBuffer + LOADER_FAT32_HEADER_BOS);
            volumeID = Read_Le_u32(sectorBuffer + LOADER_FAT32_HEADER_EXTSTART);
        }


        if (device->sectorSize != bytesPerSector)
        {
            if (!Create_Transform_Device(device, bytesPerSector, false, &data->deviceData))
                continue; // TODO: Maybe not try back up bootsector

            data->usedDevice = &data->deviceData;
            data->useDevice = true;
        }
        else
        {
            data->usedDevice = device;
            data->useDevice = false;
        }


        data->buffer = malloc(bytesPerSector);
        if (!data->buffer)
        {
            if (data->useDevice)
                data->usedDevice->operations->close(data->usedDevice);
            continue; // TODO: Maybe not try back up bootsector
        }

        data->version = version;

        data->fatSector = reservedSectors;
        data->fatSize = fatSectors;

        data->dataSector = nonDataSectors;
        data->dataSize = dataSectors;

        data->bytesPerCluster = (uint32_t)bytesPerSector * (uint32_t)sectorsPerCluster;
        data->totalSectors = totalSectors;
        data->totalClusters = dataClusters;

        data->bytesPerSector = bytesPerSector;
        data->sectorsPerCluster = sectorsPerCluster;
        data->reservedSectors = reservedSectors;

        data->fatCount = fatCount;
        
        if (version != FAT_32)
        {
            data->specific.fat12_16.rootDirSector = rootDirEntryStart;
            data->specific.fat12_16.rootDirEntryCount = rootDirEntryCount;
            data->activeFat = FAT_ACTIVE_ALL;
        }
        else
        {
            const uint16_t extFlags = Read_Le_u16(sectorBuffer + LOADER_FAT32_HEADER_EXF);
            const uint32_t rootCluster = Read_Le_u32(sectorBuffer + LOADER_FAT32_HEADER_ROC);
            const uint16_t backupBootsector = Read_Le_u16(sectorBuffer + LOADER_FAT32_HEADER_BBS);

            data->specific.fat32.rootDirCluster = rootCluster;
            data->specific.fat32.backupBootsector = backupBootsector;
            data->activeFat = (extFlags & (1 << 7)) ? (extFlags & 15) : FAT_ACTIVE_ALL;
        }


        data->readWithLFN = true;

        found = true;
        break;
    }

    if (sectorsForBPB * device->sectorSize > sizeof(bpb_buffer))
        free(sectorBuffer);

    if (!found)
    {
        free(data);
        return false;
    }

    out->device = device;

    out->operations = &FAT_Operations;
    out->data = data;

    return true;
}
