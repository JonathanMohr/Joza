#include "elf.h"
#include "paging.h"
#include <print.h>
#include <base.h>

#include <firmware.h>
#include <memory.h>

#include <device.h>
#include <partition.h>
#include <filesystem.h>

void main(void)
{
    Clear();
    PutString("Hello World from the Joza-Loader\r\n");


    if (!Memory_Initialize())
    {
        PutString("Could not initialize memory\r\n");
        goto end;
    }


    if (!Disk_Initialize())
    {
        PutString("Initializing disk failed!\r\n");
        goto end;
    }

    Disk_Device disk;
    if (!Create_Disk_Device(&disk, &BootDisk))
    {
        PutString("Creating disk device failed!\r\n");
        Disk_Close(&BootDisk);
        goto end;
    }


    Partition_Table partitionTable = {0};
    if (!Partition_Table_Read(&partitionTable, &disk))
    {
        PutString("Reading partition table failed!\r\n");
        disk.operations->close(&disk);
        goto end;
    }

    bool found = false;
    Disk_Device partitionDevice;
    Filesystem filesystem;
    for (size_t i = 0; i < partitionTable.partitionCount; i++)
    {
        Partition* partition = &partitionTable.partitions[i];
        if (!Partition_Open(&partitionDevice, &disk, partition))
        {
            PutString("Could not open device for partition!\r\n");
            partitionTable.free(&partitionTable);
            disk.operations->close(&disk);
            goto end;
        }

        if (Filesystem_Open(&filesystem, &partitionDevice))
        {
            found = true;
            break;
        }

        partitionDevice.operations->close(&partitionDevice);
    }

    if (!found)
    {
        PutString("Could not find a partition with a filesystem!\r\n");
        partitionTable.free(&partitionTable);
        disk.operations->close(&disk);
        goto end;
    }


    File kernel;
    if (!Filesystem_GetEntry(&filesystem, "/sys/kernel.sys", NULL, &kernel))
    {
        PutString("Could not find kernel file!\r\n");
        filesystem.operations->close(&filesystem);
        partitionDevice.operations->close(&partitionDevice);
        partitionTable.free(&partitionTable);
        disk.operations->close(&disk);
        goto end;
    }


    // TODO: Actually read ELF stuff for kernel and reserve memory


    uphysptr_t addressSpace = Memory_Paging_CreateAddressSpace();
    if (!addressSpace)
    {
        PutString("Could not create address space for kernel!\r\n");
        filesystem.operations->closeFile(&filesystem, &kernel);
        filesystem.operations->close(&filesystem);
        partitionDevice.operations->close(&partitionDevice);
        partitionTable.free(&partitionTable);
        disk.operations->close(&disk);
        goto end;
    }

    if (!Memory_Paging_Map(addressSpace, 0, 0, Memory_GetAddressLimit() / PAGE_SIZE, MEMORY_PAGING_WRITABLE | MEMORY_PAGING_EXECUTABLE))
    {
        PutString("Could not map identity!\r\n");
        filesystem.operations->closeFile(&filesystem, &kernel);
        filesystem.operations->close(&filesystem);
        partitionDevice.operations->close(&partitionDevice);
        partitionTable.free(&partitionTable);
        disk.operations->close(&disk);
        goto end;
    }


    uvirtptr_t entryPoint;
    if (!ELF_LoadKernel(addressSpace, &filesystem, &kernel, &entryPoint))
    {
        PutString("Could not load kernel ELF!\r\n");
        filesystem.operations->closeFile(&filesystem, &kernel);
        filesystem.operations->close(&filesystem);
        partitionDevice.operations->close(&partitionDevice);
        partitionTable.free(&partitionTable);
        disk.operations->close(&disk);
        goto end;
    }


    filesystem.operations->closeFile(&filesystem, &kernel);


    filesystem.operations->close(&filesystem);
    partitionDevice.operations->close(&partitionDevice);
    partitionTable.free(&partitionTable);
    disk.operations->close(&disk);


    if (!Firmware_Exit())
    {
        PutString("Could not exit firmware!\r\n");
        goto end;
    }

    MemoryMap* map = Memory_GetMap();
    if (!map)
    {
        // TODO: Print something?
        goto end;
    }


    // TODO: Load kernel


end:
    // TODO: Restart
    for(;;);
}
