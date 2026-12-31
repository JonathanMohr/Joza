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
    FAT_Dir_ReadEntry,
    FAT_Dir_LookupEntry,
    FAT_File_Read,
    FAT_File_Seek,
    false
};


void FAT_Close(Filesystem* fs)
{
    FAT_Data* data = fs->data;

    if (data->useDevice)
        data->usedDevice->operations->close(data->usedDevice);

    free(data->buffer);
    free(data);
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
