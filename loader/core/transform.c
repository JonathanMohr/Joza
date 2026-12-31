#include "device.h"
#include "disk.h"
#include <transform.h>

#include <base.h>
#include <memory.h>


#define DISK_SECTORSIZE_MAX ((Disk_SectorSize)-1)


typedef enum
{
    SSR_IDENTITY,
    SSR_TARGET_MULTIPLE,
    SSR_SOURCE_MULTIPLE,
    SSR_GENERAL
} SectorSizeRelation;

typedef struct
{
    Disk_Device* source;

    uint8_t* scratch;
    Disk_SectorSize scratchSourceSectors;

    Disk_SectorSize targetSectorSize;
    Disk_SectorSize ratio;
    SectorSizeRelation relation;

    bool ownsSource;
} Transform_Data;


static void TRD_MulDiv(Disk_SectorSize a, Disk_SectorSize b, Disk_SectorSize c, Disk_SectorSize* quot, Disk_SectorSize* rem)
{
    Disk_SectorSize q = 0;
    Disk_SectorSize m = 0;

    for (Disk_SectorSize bit = DISK_SECTORSIZE_MAX - DISK_SECTORSIZE_MAX / 2; bit != 0; bit /= 2)
    {
        q += q;
        if (m >= c - m)
        {
            m -= c - m;
            q++;
        }
        else
            m += m;

        if (b & bit)
        {
            if (m >= c - a)
            {
                m -= c - a;
                q++;
            }
            else 
                m += a;
        }
    }

    *quot = q;
    *rem = m;
}


static Disk_SectorSize TRD_Read_Identity(Transform_Data* data, uint8_t* buffer, Disk_SectorSize sector, Disk_SectorSize count)
{
    return data->source->operations->read(data->source, buffer, sector, count);
}

static Disk_SectorSize TRD_Read_TargetMultiple(Transform_Data* data, uint8_t* buffer, Disk_SectorSize sector, Disk_SectorSize count)
{
    const Disk_SectorSize srcSector = sector * data->ratio;
    const Disk_SectorSize srcCount = count * data->ratio;
    const Disk_SectorSize srcRead = data->source->operations->read(data->source, buffer, srcSector, srcCount);
    return srcRead / data->ratio;
}

static bool TRD_ReadPartial(Transform_Data* data, uint8_t* buffer, Disk_SectorSize srcSector, Disk_SectorSize subOffset, Disk_SectorSize count)
{
    if (data->source->operations->read(data->source, data->scratch, srcSector, 1) != 1)
        return false;

    memcpy(buffer, data->scratch + (size_t)subOffset * data->targetSectorSize, (size_t)count * (size_t)data->targetSectorSize);
    return true;
}

static Disk_SectorSize TRD_Read_SourceMultiple(Transform_Data* data, uint8_t* buffer, Disk_SectorSize sector, Disk_SectorSize count)
{
    Disk_SectorSize srcSector = sector / data->ratio;
    const Disk_SectorSize subOffset = sector % data->ratio;
    Disk_SectorSize done = 0;

    if (subOffset != 0)
    {
        const Disk_SectorSize available = data->ratio - subOffset;
        const Disk_SectorSize head = (count < available) ? count : available;

        if (!TRD_ReadPartial(data, buffer, srcSector, subOffset, head))
            return 0;

        done = head;
        srcSector++;
    }

    const Disk_SectorSize whole = (count - done) / data->ratio;
    if (whole != 0)
    {
        const Disk_SectorSize got = data->source->operations->read(data->source, buffer + (size_t)done * data->targetSectorSize, srcSector, whole);

        done += got * data->ratio;
        if (got < whole)
            return done;

        srcSector += whole;
    }

    const Disk_SectorSize tail = count - done;
    if (tail != 0 && TRD_ReadPartial(data, buffer + (size_t)done * data->targetSectorSize, srcSector, 0, tail))
        done += tail;

    return done;
}

static Disk_SectorSize TRD_Read_General(Transform_Data* data, uint8_t* buffer, Disk_SectorSize sector, Disk_SectorSize count)
{
    const Disk_SectorSize q = sector / data->source->sectorSize;
    const Disk_SectorSize r = sector % data->source->sectorSize;

    Disk_SectorSize partQuot, partRem;
    TRD_MulDiv(r, data->targetSectorSize, data->source->sectorSize, &partQuot, &partRem);

    Disk_SectorSize srcSector = q * data->targetSectorSize + partQuot;
    size_t offset = (size_t)partRem;

    const size_t total = (size_t)count * (size_t)data->targetSectorSize;
    const size_t scratchBytes = (size_t)data->scratchSourceSectors * (size_t)data->source->sectorSize;

    size_t done = 0;
    while (done < total)
    {
        const size_t remaining = total - done;

        Disk_SectorSize need = data->scratchSourceSectors;
        if (remaining < scratchBytes - offset)
            need = (Disk_SectorSize)((offset + remaining - 1) / data->source->sectorSize + 1);

        const Disk_SectorSize got = data->source->operations->read(data->source, data->scratch, srcSector, need);
        if (got == 0)
            break;

        size_t bytes = (size_t)got * (size_t)data->source->sectorSize - offset;
        if (bytes > remaining)
            bytes = remaining;

        memcpy(buffer + done, data->scratch + offset, bytes);
        done += bytes;

        srcSector += (Disk_SectorSize)((offset + bytes) / data->source->sectorSize);
        offset = (offset + bytes) % data->source->sectorSize;

        if (got < need)
            break;
    }

    return (Disk_SectorSize)(done / data->targetSectorSize);
}


static Disk_SectorSize TRD_Read(Disk_Device* device, void* buffer, Disk_SectorSize sector, Disk_SectorSize count)
{
    Transform_Data* data = device->data;

    if (count == 0)
        return 0;

    if (sector >= device->totalSectors)
        return 0;

    if (count > device->totalSectors - sector)
        count = device->totalSectors - sector;

    if (count > SIZE_MAX / data->targetSectorSize)
        return 0;

    switch (data->relation)
    {
        case SSR_IDENTITY:        return TRD_Read_Identity(data, buffer, sector, count);
        case SSR_TARGET_MULTIPLE: return TRD_Read_TargetMultiple(data, buffer, sector, count);
        case SSR_SOURCE_MULTIPLE: return TRD_Read_SourceMultiple(data, buffer, sector, count);
        case SSR_GENERAL:         return TRD_Read_General(data, buffer, sector, count);
    }

    return 0;
}


static void TRD_Close(Disk_Device* device)
{
    Transform_Data* data = device->data;

    if (data->ownsSource)
        data->source->operations->close(data->source);

    if (data->scratch)
        free(data->scratch);

    free(data);
}


const struct Disk_Device_Operations TRD_Operations = {
    TRD_Close,
    TRD_Read
};

bool Create_Transform_Device(Disk_Device* device, Disk_SectorSize targetSectorSize, bool takeOwnership, Disk_Device* outDevice)
{
    if (targetSectorSize == 0 || device->sectorSize == 0 || targetSectorSize > SIZE_MAX || device->sectorSize > SIZE_MAX)
        return false;

    Transform_Data* data = malloc(sizeof(Transform_Data));
    if (!data)
        return false;

    memset(data, 0, sizeof(Transform_Data));
    data->source = device;
    data->ownsSource = takeOwnership;
    data->targetSectorSize = targetSectorSize;

    Disk_SectorSize outSectorCount;
    if (targetSectorSize == device->sectorSize)
    {
        data->relation = SSR_IDENTITY;
        outSectorCount = device->totalSectors;
    }
    else if (targetSectorSize % device->sectorSize == 0)
    {
        data->relation = SSR_TARGET_MULTIPLE;
        data->ratio = targetSectorSize / device->sectorSize;
        outSectorCount = device->totalSectors / data->ratio;
    }
    else if (device->sectorSize % targetSectorSize == 0)
    {
        data->relation = SSR_SOURCE_MULTIPLE;
        data->ratio =  device->sectorSize / targetSectorSize;
        if (device->totalSectors > DISK_SECTORSIZE_MAX / data->ratio)
        {
            free(data);
            return false;
        }
        outSectorCount = device->totalSectors * data->ratio;

        data->scratchSourceSectors = 1;
        data->scratch = malloc((size_t)device->sectorSize);
        if (!data->scratch)
        {
            free(data);
            return false;
        }
    }
    else
    {
        data->relation = SSR_GENERAL;

        const Disk_SectorSize srcSize = device->sectorSize;

        const Disk_SectorSize whole = device->totalSectors / targetSectorSize;
        const Disk_SectorSize rest = device->totalSectors % targetSectorSize;

        Disk_SectorSize tail, unused;
        TRD_MulDiv(rest, srcSize, targetSectorSize, &tail, &unused);

        if (whole > (DISK_SECTORSIZE_MAX - tail) / srcSize)
        {
            free(data);
            return false;
        }

        outSectorCount = whole * srcSize + tail;

        Disk_SectorSize srcSectors = 4096 / device->sectorSize;
        if (srcSectors == 0)
            srcSectors = 1;

        if (device->sectorSize > SIZE_MAX / srcSectors)
        {
            free(data);
            return false;
        }

        data->scratchSourceSectors = srcSectors;
        data->scratch = malloc((size_t)srcSectors * (size_t)device->sectorSize);
        if (!data->scratch)
        {
            free(data);
            return false;
        }
    }

    outDevice->physicalSectorSize = device->physicalSectorSize;
    outDevice->sectorSize = targetSectorSize;
    outDevice->totalSectors = outSectorCount;
    
    outDevice->operations = &TRD_Operations;
    outDevice->data = data;

    return true;
}
