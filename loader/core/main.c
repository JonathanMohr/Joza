#include <print.h>

#include <device.h>
#include <partition.h>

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

    for (size_t i = 0; i < partitionTable.partitionCount; i++)
    {
        char msg[] = "Partition xx\r\n";
        
        if (i > 10)
            msg[10] = '0' + (char)((i / 10) % 10);
        else
            msg[10] = '0';

        msg[11] = '0' + (char)(i % 10);

        PutString(msg);
    }

    partitionTable.free(&partitionTable);
    disk.operations->close(&disk);

end:
    // TODO: Restart
    for(;;);
}
