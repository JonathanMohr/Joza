#include <partition.h>

#include <bytes.h>
#include <memory.h>


/*
    MBR Bootsector:
        u8 code[440]                440 bytes
        Disk signature              4 bytes
        reserved                    2 bytes
        Partition partitions[4]     64 bytes
        u16 signature               2 bytes

    Partition:
        u8 bootFlag                 1 byte
        u8 chsFirst[3]              3 bytes
        u8 type                     1 byte
        u8 chsLast[3]               3 bytes
        u32 startLBA                4 bytes
        u32 sectorCount             4 bytes
*/

#define MBR_SIGNATURE 0xAA55

#define MBR_BOOTSECTOR_DSIG 440
#define MBR_BOOTSECTOR_RES 444
#define MBR_BOOTSECTOR_PART 446
#define MBR_BOOTSECTOR_SIG  510

#define MBR_PARTITION_BFL 0
#define MBR_PARTITION_CHSF 1
#define MBR_PARTITION_TYP 4
#define MBR_PARTITION_CHSL 5
#define MBR_PARTITION_STL 8
#define MBR_PARTITION_SEC 12

#define MBR_TYPE_EMPTY     0x00
#define MBR_TYPE_PROTECTED 0xEE

static bool MBR_Read(Partition_Table* out, Disk_Device* device, uint8_t* buffer)
{
    if (device->sectorSize < 512)
        return false;;

    if (device->operations->read(device, buffer, 0, 1) != 1)
        return false;

    const uint16_t signature = Read_Le_u16(buffer + MBR_BOOTSECTOR_SIG);
    if (signature != MBR_SIGNATURE)
        return false;

    size_t valid = 0;
    for (int i = 0; i < 4; i++)
    {
        uint8_t* partition = buffer + MBR_BOOTSECTOR_PART + (size_t)i * 16;

        const uint8_t bootFlag = Read_Le_u8(partition + MBR_PARTITION_BFL);
        const uint8_t type = Read_Le_u8(partition + MBR_PARTITION_TYP);

        if (bootFlag != 0x00 && bootFlag != 0x80)
            return false;

        if (type == MBR_TYPE_PROTECTED)
            return false;
        if (type != MBR_TYPE_EMPTY)
            valid++;
    }

    if (valid == 0)
        return false;

    Partition* partitions = malloc(sizeof(Partition) * valid);
    if (!partitions)
        return false;

    valid = 0;
    for (int i = 0; i < 4; i++)
    {
        Partition* partition = &partitions[valid];
        uint8_t* rawPartition = buffer + MBR_BOOTSECTOR_PART + (size_t)i * 16;

        // const uint8_t bootFlag = Read_Le_u8(rawPartition + MBR_PARTITION_BFL);
        const uint8_t type = Read_Le_u8(rawPartition + MBR_PARTITION_TYP);
        const uint32_t startLba = Read_Le_u32(rawPartition + MBR_PARTITION_STL);
        const uint32_t sectorCount = Read_Le_u32(rawPartition + MBR_PARTITION_SEC);

        if (type == MBR_TYPE_EMPTY)
            continue;

        partition->start = startLba;
        partition->size = sectorCount;
        valid++;
    }

    out->partitions = partitions;
    out->partitionCount = valid;

    return true;
}


void Partition_Table_Free(Partition_Table* table)
{
    if (table->partitions)
        free(table->partitions);
    table->partitions = NULL;
}

bool Partition_Table_Read(Partition_Table* out, Disk_Device* device)
{
    if (device->sectorSize > SIZE_MAX)
        return false;

    uint8_t* buffer = malloc((size_t)device->sectorSize);
    bool result = false;

    if (MBR_Read(out, device, buffer))
        result = true;

    free(buffer);

    if (result)
        out->free = Partition_Table_Free;

    return result;
}


typedef struct
{
    Disk_Device* parent;
    Disk_SectorSize start;
    Disk_SectorSize size;
} Partition_Data;

void Partition_Close(Disk_Device* device)
{
    Partition_Data* data = device->data;
    free(data);
}

Disk_SectorSize Partition_Read(Disk_Device* device, void* buffer, Disk_SectorSize sector, Disk_SectorSize count)
{
    Partition_Data* data = device->data;

    if (sector > data->size)
        return 0;

    if (count > data->size - sector)
        count = data->size - sector;

    return data->parent->operations->read(data->parent, buffer, sector + data->start, count);
}

struct Disk_Device_Operations Partition_Operations = {
    Partition_Close,
    Partition_Read
};

bool Partition_Open(Disk_Device* out, Disk_Device* device, Partition* partition)
{
    Partition_Data* data = malloc(sizeof(Partition_Data));
    if (!data)
        return false;

    data->parent = device;
    data->start = partition->start;
    data->size = partition->size;

    out->physicalSectorSize = device->physicalSectorSize;
    out->sectorSize = device->sectorSize;
    out->totalSectors = partition->size;

    out->operations = &Partition_Operations;
    out->data = data;

    return true;
}
