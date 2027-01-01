#include <print.h>
#include <base.h>

#include <memory.h>

#include <device.h>
#include <partition.h>
#include <filesystem.h>

void main(void)
{
    Clear();

    PutString("Hello World from the Joza-Loader\r\n");

    MemoryMap* memoryMap = MemoryMap_Get();
    if (!memoryMap)
    {
        PutString("Could not get memory map!\r\n");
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
        goto fs_end;
    }

    char buffer[128];
    File_Size read = filesystem.operations->file_read(&filesystem, &kernel, buffer, 128);
    size_t toPrint = (read < sizeof(buffer)) ? (size_t)read : sizeof(buffer);
    PutString("/sys/kernel.sys:\r\n");
    for (size_t i = 0; i < toPrint; i++)
    {
        char c = buffer[i];
        if (c == '\n')
            PutString("\r\n");
        else
            PutChar(c);
    }

    filesystem.operations->closeFile(&filesystem, &kernel);

fs_end:
    filesystem.operations->close(&filesystem);
    partitionDevice.operations->close(&partitionDevice);
    partitionTable.free(&partitionTable);
    disk.operations->close(&disk);

end:
    // TODO: Restart
    for(;;);
}
