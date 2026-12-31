#include <fat/fat.h>

#include <bytes.h>

bool FAT_Dir_GetEntryCount(Filesystem* fs, File* dir, File_Size* entryCountOut)
{
    FAT_Data* data = fs->data;
    FAT_File_Extra* extra = dir->extra;

    File_Size entryCount = 0;

    uint32_t status;
    uint32_t cluster = extra->startCluster;

    if (extra->is_fat12_16_root)
    {
        uint8_t entries[16 * LOADER_FAT_DIRENT_SIZE];
        uint16_t total = data->specific.fat12_16.rootDirEntryCount;
        uint16_t index = 0;
        bool eod = false;

        while (!eod && index < total)
        {
            uint16_t n = FAT1X_ReadRootDirectoryEntries(data, index, 16, entries);
            if (n == 0)
                return false;

            for (uint16_t i = 0; i < n; i++)
            {
                uint8_t* entry = entries + i * LOADER_FAT_DIRENT_SIZE;

                if (Read_Le_u8(entry + LOADER_FAT_DIRENT_NAM) == LOADER_FAT_ENTRY_FREE)
                {
                    eod = true;
                    break;
                }

                if (Read_Le_u8(entry + LOADER_FAT_DIRENT_NAM) == LOADER_FAT_ENTRY_DELETED ||
                    Read_Le_u8(entry + LOADER_FAT_DIRENT_ATR) == LOADER_FAT_LFN_ATTRIBUTE ||
                    Read_Le_u8(entry + LOADER_FAT_DIRENT_ATR) & LOADER_FAT_ENTRY_VOLUME_LABEL)
                    continue;

                if (Read_Le_u8(entry + LOADER_FAT_DIRENT_NAM) == '.')
                    continue;

                entryCount++;
            }

            index += n;
        }

        *entryCountOut = entryCount;
        return true;
    }

    if (cluster == 0)
    {
        *entryCountOut = 0;
        return true;
    }

    bool eod = false;
    uint32_t mark = cluster;
    uint32_t steps = 0;
    uint32_t power = 1;

    while (!eod && (status = FAT_Cluster(data, cluster)) == FAT_CLUSTER_NORMAL)
    {
        for (uint32_t s = 0; s < data->sectorsPerCluster && !eod; s++)
        {
            if (data->usedDevice->operations->read(data->usedDevice, data->buffer, FAT_GetClusterStart(data, cluster) + s, 1) != 1)
                return false;

            uint8_t* entries = data->buffer;

            for (uint32_t i = 0; i < data->bytesPerSector / LOADER_FAT_DIRENT_SIZE; i++)
            {
                uint8_t* entry = entries + i * LOADER_FAT_DIRENT_SIZE;

                if (Read_Le_u8(entry + LOADER_FAT_DIRENT_NAM) == LOADER_FAT_ENTRY_FREE)
                {
                    eod = true;
                    break;
                }

                if (Read_Le_u8(entry + LOADER_FAT_DIRENT_NAM) == LOADER_FAT_ENTRY_DELETED ||
                    Read_Le_u8(entry + LOADER_FAT_DIRENT_ATR) == LOADER_FAT_LFN_ATTRIBUTE ||
                    Read_Le_u8(entry + LOADER_FAT_DIRENT_ATR) & LOADER_FAT_ENTRY_VOLUME_LABEL)
                    continue;

                if (Read_Le_u8(entry + LOADER_FAT_DIRENT_NAM) == '.')
                    continue;

                entryCount++;
            }
        }

        if (!eod)
        {
            if (!FAT_ReadFAT(data, cluster, &cluster))
                return false;

            if (cluster == mark)
                return false;
            else if (++steps == power)
            {
                mark = cluster;
                power *= 2;
                steps = 0;
            }
        }
    }

    if (!eod && status != FAT_CLUSTER_EOC)
        return false;

    *entryCountOut = entryCount;
    return true;
}

bool FAT_Dir_ReadEntry(Filesystem* fs, File* dir, File* entryOut)
{
    // TODO
    (void)fs;
    (void)dir;
    (void)entryOut;
    return false;
}

bool FAT_Dir_LookupEntry(Filesystem* fs, File* dir, const char* name, File* entryOut)
{
    // TODO
    (void)fs;
    (void)dir;
    (void)name;
    (void)entryOut;
    return false;
}
