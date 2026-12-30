#include <disk.h>

#include <bootdisk.h>
#include <interrupt.h>

#include <bytes.h>
#include <keyword.h>


bool BIOS_Disk_SetInfo(Disk* disk, uint8_t number, uint8_t flags)
{
    Registers regs = {0};

    if (flags & BIOS_DISK_FLAGS_EXTENSIONS)
    {
        static_assert(sizeof(real_mode_buffer) >= 0x1E, "real_mode_buffer too small (< 0x1E) for INT 13h AH=48h result");
        memset(real_mode_buffer, 0, 0x1E);
        Write_Le_u16(real_mode_buffer, 0x1E);

        regs.eax = 0x4800; // AH = 48h
        regs.edx = number; // DL = number
        regs.ds = 0; // real_mode_buffer is located in the first 64 KiB
        regs.esi = (uint16_t)(uintptr_t)real_mode_buffer;
        regs.eflags = BIOS_EFLAGS_CARRY;
        BIOS_Interrupt(0x13, &regs);

        if (regs.eflags & BIOS_EFLAGS_CARRY)
            return false;

        const uint16_t informationFlags = Read_Le_u16(real_mode_buffer + 0x02);

        uint16_t bytesPerSector = Read_Le_u16(real_mode_buffer + 0x18);
        const uint64_t totalSectors = Read_Le_u64(real_mode_buffer + 0x10);

        const uint32_t cylinderCount = (informationFlags & 0x0002) ? Read_Le_u32(real_mode_buffer + 0x04) : 0;
        const uint32_t headCount = (informationFlags & 0x0002) ? Read_Le_u32(real_mode_buffer + 0x08) : 0;
        const uint32_t sectorsPerTrack = (informationFlags & 0x0002) ? Read_Le_u32(real_mode_buffer + 0x0C) : 0;

        if (bytesPerSector == 0)
        {
            bytesPerSector = 512;

            if (number >= 0x80)
            {
                static_assert(sizeof(real_mode_buffer) >= 0x13, "real_mode_buffer too small (< 0x13) for INT 13h AH=4Bh result");
                memset(real_mode_buffer, 0, 0x13);
                Write_Le_u8(real_mode_buffer, 0x13);

                regs.eax = 0x4B01; // AH = 4Bh, AL = 01h
                regs.edx = number; // DL = number
                regs.ds = 0; // real_mode_buffer is located in the first 64 KiB
                regs.esi = (uint16_t)(uintptr_t)real_mode_buffer;
                regs.eflags = BIOS_EFLAGS_CARRY;
                BIOS_Interrupt(0x13, &regs);

                if (!(regs.eflags & BIOS_EFLAGS_CARRY) &&
                    Read_Le_u8(real_mode_buffer + 2) == number &&
                    (Read_Le_u8(real_mode_buffer + 1) & 0x0F) == 0x00)
                    bytesPerSector = 2048;
            }
            else
            {
                // TODO: Maybe do something
            }
        }

        disk->physicalSectorSize = bytesPerSector;
        disk->sectorSize = bytesPerSector;
        disk->totalSectors = totalSectors;

        disk->cylinderCount = cylinderCount;
        disk->headCount = headCount;
        disk->sectorsPerTrack = sectorsPerTrack;
    }
    else
    {
        regs.eax = 0x0800; // AH = 08h
        regs.edx = number; // DL = number
        regs.es = 0;
        regs.edi = 0;
        regs.eflags = BIOS_EFLAGS_CARRY;
        BIOS_Interrupt(0x13, &regs);

        if (regs.eflags & BIOS_EFLAGS_CARRY)
            return false;

        const uint16_t maxCylinder = (uint16_t)((uint16_t)(regs.ecx & 0xC0) << 2) | (uint8_t)(regs.ecx >> 8);
        const uint16_t cylinderCount = maxCylinder + 1;
        const uint16_t headCount = (uint16_t)((uint8_t)(regs.edx >> 8)) + 1;
        const uint8_t sectorsPerTrack = (uint8_t)(regs.ecx & 0x3F);
        const uint32_t totalSectors = (uint32_t)cylinderCount * (uint32_t)headCount * (uint32_t)sectorsPerTrack;

        if (sectorsPerTrack == 0)
            return false;

        const uint16_t driveParameterTableSegment = regs.es;
        const uint16_t driveParameterTableOffset = (uint16_t)regs.edi;
        const uint8_t* driveParameterTable = (void*)((uintptr_t)driveParameterTableSegment * 16 + (uintptr_t)driveParameterTableOffset);

        regs.eax = 0x1500; // AH = 15h
        regs.edx = number; // DL = number
        regs.eflags = BIOS_EFLAGS_CARRY;
        BIOS_Interrupt(0x13, &regs);

        uint32_t bytesPerSector;
        if ((regs.eflags & BIOS_EFLAGS_CARRY) == 0)
        {
            const uint8_t type = (uint8_t)(regs.eax >> 8);

            if (type == 0x01 || type == 0x02)
            {
                const uint8_t bytesPerSectorCode = Read_Le_u8(driveParameterTable + 0x03);
                switch (bytesPerSectorCode)
                {
                    case 0: bytesPerSector = 128; break;
                    case 1: bytesPerSector = 256; break;
                    case 2: bytesPerSector = 512; break;
                    case 3: bytesPerSector = 1024; break;
                    default:
                        return false;
                }
            }
            else if (type == 0x03)
            {
                bytesPerSector = 512;
            }
            else
                return false;
        }
        else if (number < 0x80)
        {
            bytesPerSector = 512;
        }
        else
            return false;

        disk->physicalSectorSize = bytesPerSector;
        disk->sectorSize = bytesPerSector;
        disk->totalSectors = totalSectors;
        
        disk->cylinderCount = cylinderCount;
        disk->headCount = headCount;
        disk->sectorsPerTrack = sectorsPerTrack;
    }

    disk->disk = number;
    disk->flags = flags;

    return true;
}


Disk BootDisk;

bool Disk_Initialize(void)
{
    if (!BIOS_Disk_SetInfo(&BootDisk, boot_drive, boot_drive_flags))
        return false;

    return true;
}


void Disk_Close(Disk* disk)
{
    (void)disk;
}

Disk_SectorSize Disk_Read(Disk* disk, void* buffer, Disk_SectorSize sector, Disk_SectorSize count)
{
    if (disk->sectorSize > sizeof(real_mode_buffer_big) || disk->sectorSize > SIZE_MAX)
        return 0; // TODO

    if (sector > disk->totalSectors)
        return 0;

    if (count > disk->totalSectors - sector)
        count = disk->totalSectors - sector;

    const Disk_SectorSize totalCount = count;
    uint8_t* buf = (uint8_t*)buffer;

    // real_mode_buffer_big is located in the first 64 KiB
    uint16_t bufferSegment = (uint16_t)((uintptr_t)real_mode_buffer_big / 16);
    uint16_t bufferOffset = (uint16_t)((uintptr_t)real_mode_buffer_big % 16);

    Registers regs = {0};
    if (disk->flags & BIOS_DISK_FLAGS_EXTENSIONS)
    {
        while (count > 0)
        {
            int success = 0;
            for (int i = 0; i < 3; i++)
            {
                static_assert(sizeof(real_mode_buffer) >= 0x10, "real_mode_buffer too small (< 0x10) for INT 13h AH=42h");

                Write_Le_u16(real_mode_buffer, 0x10);
                Write_Le_u16(real_mode_buffer + 2, 1);
                Write_Le_u16(real_mode_buffer + 4, bufferOffset);
                Write_Le_u16(real_mode_buffer + 6, bufferSegment);
                Write_Le_u64(real_mode_buffer + 8, sector);

                regs.eax = 0x4200; // AH = 42h
                regs.edx = disk->disk; // DL = disk
                regs.ds = 0; // real_mode_buffer is located in the first 64 KiB
                regs.esi = (uint16_t)(uintptr_t)real_mode_buffer;
                regs.eflags = BIOS_EFLAGS_CARRY;
                BIOS_Interrupt(0x13, &regs);

                if (regs.eflags & BIOS_EFLAGS_CARRY)
                {
                    regs.eax = 0x0000; // AH = 00h
                    regs.edx = disk->disk; // DL = disk
                    BIOS_Interrupt(0x13, &regs);
                    continue;
                }

                memcpy(buf, real_mode_buffer_big, (size_t)disk->sectorSize);

                count--;
                sector++;
                buf += (size_t)disk->sectorSize;

                success = 1;
                break;
            }
            if (success == 0)
                break;
        }
    }
    else
    {
        if (disk->headCount == 0 || disk->sectorsPerTrack == 0)
            return 0;

        while (count > 0)
        {
            int success = 0;
            for (int i = 0; i < 3; i++)
            {
                uint64_t cylinder = (uint64_t)((uint64_t)sector / ((uint64_t)disk->headCount * (uint64_t)disk->sectorsPerTrack));
                uint64_t temp = sector % ((uint64_t)disk->headCount * (uint64_t)disk->sectorsPerTrack);
                uint64_t head = temp / (uint64_t)disk->sectorsPerTrack;
                uint64_t sectorCHS = temp % (uint64_t)disk->sectorsPerTrack + 1;

                if (cylinder > 0x3FF || head > 0xFF || sectorCHS > 0x3F)
                    break;

                regs.eax = 0x0201; // AH = 02h, AL = sector count
                regs.ecx = (uint16_t)(cylinder << 8) | (uint16_t)((cylinder >> 2) & 0xC0) | (uint16_t)(sectorCHS & 0x3F); // CH = lower 8-bit of cylinder, CL = sector + higher 2-bit of cylinder
                regs.edx = (uint16_t)((uint16_t)head << 8) | (uint16_t)disk->disk; // DH = head, DL = disk
                regs.es = bufferSegment;
                regs.ebx = bufferOffset;
                regs.eflags = BIOS_EFLAGS_CARRY;
                BIOS_Interrupt(0x13, &regs);

                if (regs.eflags & BIOS_EFLAGS_CARRY)
                {
                    regs.eax = 0x0000; // AH = 00h
                    regs.edx = disk->disk; // DL = disk
                    BIOS_Interrupt(0x13, &regs);
                    continue;
                }

                memcpy(buf, real_mode_buffer_big, (size_t)disk->sectorSize);

                count--;
                sector++;
                buf += (size_t)disk->sectorSize;

                success = 1;
                break;
            }
            if (success == 0)
                break;
        }
    }

    return totalCount - count;
}
