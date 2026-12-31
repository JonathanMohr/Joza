#ifndef LOADER_PARTITION_H
#define LOADER_PARTITION_H


#include <bool.h>
#include <types.h>
#include <device.h>


#ifdef __cplusplus
extern "C" {
#endif


typedef struct Partition
{
    Disk_SectorSize start;
    Disk_SectorSize size;
} Partition;

typedef struct Partition_Table
{
    void (*free)(struct Partition_Table* table);

    Partition* partitions;
    size_t partitionCount;
} Partition_Table;

bool Partition_Table_Read(Partition_Table* out, Disk_Device* device);

bool Partition_Open(Disk_Device* out, Disk_Device* device, Partition* partition);


#ifdef __cplusplus
}
#endif

#endif
