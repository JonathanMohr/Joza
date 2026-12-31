#include <print.h>

#include <device.h>
#include <partition.h>
#include <filesystem.h>

void main(void)
{
    Clear();

    PutString("Hello World from the Joza-Loader\r\n");

    if (!Disk_Initialize())
    {
        PutString("Initializing disk failed!\r\n");
        goto end;
    }

    if (BootDisk.sectorSize > 4096)
    {
        PutString("Sector size of boot disk too big...\r\n");
        Disk_Close(&BootDisk);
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

    filesystem.operations->close(&filesystem);
    partitionDevice.operations->close(&partitionDevice);
    partitionTable.free(&partitionTable);
    disk.operations->close(&disk);

end:
    // TODO: Restart
    for(;;);
}
