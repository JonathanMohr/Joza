#include <print.h>

#include <disk.h>

void main(void)
{
    Clear();

    if (!Disk_Initialize())
    {
        PutString("Initializing disk failed!\r\n");
        goto end;
    }

    PutString("Hello World from the Joza-Loader\r\n");

    if (BootDisk.sectorSize > 4096)
    {
        PutString("Sector size of boot disk too big...\r\n");
        goto end;
    }

    uint8_t buffer[4096];
    Disk_SectorSize read = Disk_Read(&BootDisk, buffer, 0, 1);

    if (read == 0)
        PutString("Read failed!\r\n");
    else if (read == 1)
        PutString("Read succeeded!\r\n");
    else
        PutString("Read succeeded even more (it failed)!\r\n");

end:
    // TODO: Restart
    for(;;);
}
