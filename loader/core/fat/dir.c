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

bool FAT_Dir_Reset(Filesystem* fs, File* dir)
{
    // TODO
    (void)fs;
    (void)dir;
    return false;
}

bool FAT_Dir_ReadEntry(Filesystem* fs, File* dir, File* entryOut)
{
    FAT_Data* data = fs->data;
    FAT_File_Extra* extra = dir->extra;

    uint16_t lfnChars[20 * 13];
    uint8_t lfnExpected = 0;
    uint8_t lfnChecksum = 0;
    bool haveLfn = false;

    while (1)
    {
        uint32_t entryCluster;
        uint32_t entryIndex;
        uint8_t entry[LOADER_FAT_DIRENT_SIZE];

        if (extra->is_fat12_16_root)
        {
            if (dir->pos >= data->specific.fat12_16.rootDirEntryCount)
                return false;

            entryIndex = (uint32_t)dir->pos;
            entryCluster = 0;

            if (FAT1X_ReadRootDirectoryEntries(data, (uint16_t)entryIndex, 1, entry) != 1)
                return false;
        }
        else
        {
            const uint32_t entriesPerCluster = data->bytesPerCluster / LOADER_FAT_DIRENT_SIZE;
            uint32_t indexInCluster = dir->pos % entriesPerCluster;
            uint32_t offsetInCluster = indexInCluster * LOADER_FAT_DIRENT_SIZE;

            if (indexInCluster == 0 && dir->pos != 0)
            {
                if (FAT_Cluster(data, extra->currentCluster) != FAT_CLUSTER_NORMAL)
                    return false;

                uint32_t nextCluster;
                if (!FAT_ReadFAT(data, extra->currentCluster, &nextCluster))
                    return false;

                if (FAT_Cluster(data, extra->currentCluster) != FAT_CLUSTER_NORMAL)
                    return false;

                extra->currentCluster = nextCluster;
            }

            if (FAT_Cluster(data, extra->currentCluster) != FAT_CLUSTER_NORMAL)
                return false;

            const uint32_t sectorOffset = offsetInCluster / data->bytesPerSector;
            const uint32_t offsetInSector = offsetInCluster % data->bytesPerSector;

            if (data->usedDevice->operations->read(data->usedDevice, data->buffer, FAT_GetClusterStart(data, extra->currentCluster) + sectorOffset, 1) != 1)
                return false;

            entryCluster = extra->currentCluster;
            entryIndex = indexInCluster;
            memcpy(&entry, data->buffer + offsetInSector, LOADER_FAT_DIRENT_SIZE);
        }

        dir->pos++;

        if (Read_Le_u8(entry + LOADER_FAT_DIRENT_NAM) == LOADER_FAT_ENTRY_FREE)
            return false;

        if (Read_Le_u8(entry + LOADER_FAT_DIRENT_NAM) == LOADER_FAT_ENTRY_DELETED)
        {
            haveLfn = false;
            continue;
        }

        if (Read_Le_u8(entry + LOADER_FAT_DIRENT_ATR) == LOADER_FAT_LFN_ATTRIBUTE)
        {
            // TODO: Make a little better

            if (!data->readWithLFN) continue;

            const uint8_t order = Read_Le_u8(entry + LOADER_FAT_LFNENT_ORD);

            const uint8_t sequence = order & 0x1F;
            const bool isLast = (order & 0x40) ? true : false;

            if (sequence == 0 || sequence > 20)
            {
                haveLfn = false;
                continue;
            }

            if (isLast)
            {
                memset(lfnChars, 0, sizeof(lfnChars));
                lfnExpected = sequence;
                lfnChecksum = Read_Le_u8(entry + LOADER_FAT_LFNENT_CHE);
                haveLfn = true;
            }
            else if (!haveLfn || sequence != lfnExpected - 1 || Read_Le_u8(entry + LOADER_FAT_LFNENT_CHE) != lfnChecksum)
            {
                haveLfn = false;
                continue;
            }
            else
                lfnExpected = sequence;

            uint16_t chars[13];
            FAT_LFN_ExtractChars(entry, chars);
            memcpy(&lfnChars[(sequence - 1) * 13], chars, sizeof(chars));

            continue;
        }

        if (Read_Le_u8(entry + LOADER_FAT_DIRENT_ATR) & LOADER_FAT_ENTRY_VOLUME_LABEL)
        {
            haveLfn = false;
            continue;
        }

        if (Read_Le_u8(entry + LOADER_FAT_DIRENT_NAM) == '.')
        {
            haveLfn = false;
            continue;
        }

        const bool useLfn = (haveLfn && lfnExpected == 1 && FAT_LFN_Checksum(entry + LOADER_FAT_DIRENT_NAM) == lfnChecksum) ? true : false;

        if (useLfn)
        {
            const size_t lfnLen = Charsets_Unicode_UTF16_Length(lfnChars, 20 * 13);
            const size_t cap = sizeof(entryOut->name) - 1;
        }
    }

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
