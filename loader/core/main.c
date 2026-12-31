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

    File root;
    if (!filesystem.operations->getRoot(&filesystem, &root))
    {
        PutString("Could not get root directory!\r\n");
        goto fs_end;
    }

    char name[FILE_NAME_MAX + 1];
    File entry;

    while (filesystem.operations->dir_readEntry(&filesystem, &root, &entry, name))
    {
        if (entry.type == FILE_TYPE_DIRECTORY)
            PutString("<DIR>  ");
        else
            PutString("<FILE> ");
        PutString(name);
        PutString("\r\n");

        filesystem.operations->closeFile(&filesystem, &entry);
    }

    filesystem.operations->closeFile(&filesystem, &root);

fs_end:
    filesystem.operations->close(&filesystem);
    partitionDevice.operations->close(&partitionDevice);
    partitionTable.free(&partitionTable);
    disk.operations->close(&disk);

end:
    // TODO: Restart
    for(;;);
}
