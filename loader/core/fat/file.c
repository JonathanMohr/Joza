#include <fat/fat.h>

#include <base.h>

File_Size FAT_File_Read(Filesystem* fs, File* file, void* buffer, File_Size size)
{
    FAT_Data* data = fs->data;
    FAT_File_Extra* extra = file->extra;

    if (file->pos >= file->size)
        return 0;

    if (size > file->size - file->pos)
        size = file->size - file->pos;

    File_Size read = 0;
    uint32_t cluster = extra->currentCluster;
    uint32_t offsetInCluster = (uint32_t)(file->pos % (File_Size)data->bytesPerCluster);

    if (offsetInCluster == 0 && file->pos != 0)
        offsetInCluster = data->bytesPerCluster;

    while (read < size)
    {
        if (offsetInCluster >= data->bytesPerCluster)
        {
            uint32_t next;
            if (!FAT_ReadFAT(data, cluster, &next))
                break;
            if (FAT_Cluster(data, next) != FAT_CLUSTER_NORMAL)
                break;

            cluster = next;
            offsetInCluster = 0;
        }

        uint32_t sectorInCluster = offsetInCluster / data->bytesPerSector;
        uint32_t offsetInSector = offsetInCluster % data->bytesPerSector;

        uint32_t chunk = data->bytesPerSector - offsetInSector;
        if ((File_Size)chunk > size - read)
            chunk = (uint32_t)(size - read);

        if (data->usedDevice->operations->read(data->usedDevice, data->buffer, FAT_GetClusterStart(data, cluster) + sectorInCluster, 1) != 1)
            break;

        memcpy((uint8_t*)buffer + read, (uint8_t*)data->buffer + offsetInSector, chunk);

        read += chunk;
        file->pos += chunk;
        offsetInCluster += chunk;
        extra->currentCluster = cluster;
    }

    return read;
}

bool FAT_File_Seek(Filesystem* fs, File* file, File_Size pos)
{
    FAT_Data* data = fs->data;
    FAT_File_Extra* extra = file->extra;

    if (pos > file->size)
        return false;

    if (pos == 0)
    {
        file->pos = 0;
        extra->currentCluster = extra->startCluster;
        return true;
    }

    const uint32_t targetIndex = (uint32_t)((pos - 1) / data->bytesPerCluster);
    
    uint32_t cluster = extra->startCluster;
    uint32_t index = 0;

    if (file->pos > 0)
    {
        uint32_t currentIndex = (uint32_t)((file->pos - 1) / data->bytesPerCluster);
        if (currentIndex <= targetIndex)
        {
            cluster = extra->currentCluster;
            index = currentIndex;
        }
    }

    while (index < targetIndex)
    {
        uint32_t next;
        if (!FAT_ReadFAT(data, cluster, &next))
            return false;
        if (FAT_Cluster(data, next) != FAT_CLUSTER_NORMAL)
            return false;

        cluster = next;
        index++;
    }

    file->pos = pos;
    extra->currentCluster = cluster;
    return true;
}
