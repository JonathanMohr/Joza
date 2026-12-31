#ifndef LOADER_FAT_FAT_H
#define LOADER_FAT_FAT_H


#include "device.h"
#include "disk.h"
#include <bool.h>
#include <filesystem.h>


#ifdef __cplusplus
extern "C" {
#endif


#define LOADER_FAT_HEADER_OEM 3

#define LOADER_FAT_HEADER_BPS 11
#define LOADER_FAT_HEADER_SPC 13
#define LOADER_FAT_HEADER_RES 14

#define LOADER_FAT_HEADER_FAC 16
#define LOADER_FAT_HEADER_RDC 17
#define LOADER_FAT_HEADER_TOS 19

#define LOADER_FAT_HEADER_MED 21

#define LOADER_FAT_HEADER_FAS 22

#define LOADER_FAT_HEADER_SPT 24
#define LOADER_FAT_HEADER_NOH 26

#define LOADER_FAT_HEADER_HIS 28
#define LOADER_FAT_HEADER_LTS 32

#define LOADER_FAT1X_HEADER_DRN 36
#define LOADER_FAT1X_HEADER_RES 37
#define LOADER_FAT1X_HEADER_BOS 38

#define LOADER_FAT1X_HEADER_EXTSTART 39

#define LOADER_FAT32_HEADER_FAS32 36
#define LOADER_FAT32_HEADER_EXF 40
#define LOADER_FAT32_HEADER_FSV 42
#define LOADER_FAT32_HEADER_ROC 44
#define LOADER_FAT32_HEADER_FIS 48
#define LOADER_FAT32_HEADER_BBS 50
#define LOADER_FAT32_HEADER_RES12 52

#define LOADER_FAT32_HEADER_DRN 64
#define LOADER_FAT32_HEADER_RES 65
#define LOADER_FAT32_HEADER_BOS 66

#define LOADER_FAT32_HEADER_EXTSTART 67

#define LOADER_FAT_SIGNATURE 0xAA55


#define LOADER_FAT_FSINFO_LES 0
#define LOADER_FAT_FSINFO_STS 484
#define LOADER_FAT_FSINFO_FCC 488
#define LOADER_FAT_FSINFO_NFC 452
#define LOADER_FAT_FSINFO_TRS 508


#define LOADER_FAT_BOOT_SIGNATURE_EXTENDED_BOOT_SIGNATURE_OLD 0x28
#define LOADER_FAT_BOOT_SIGNATURE_EXTENDED_BOOT_SIGNATURE 0x29


#define LOADER_FAT_MEDIA_DESCRIPTOR_DISK                  0xF8

#define LOADER_FAT_MEDIA_DESCRIPTOR_FLOPPY_1_44M_OR_2_88M 0xF0
#define LOADER_FAT_MEDIA_DESCRIPTOR_FLOPPY_720K_OR_1_2M   0xF9
#define LOADER_FAT_MEDIA_DESCRIPTOR_FLOPPY_320K_1P        0xFA
#define LOADER_FAT_MEDIA_DESCRIPTOR_FLOPPY_640K           0xFB
#define LOADER_FAT_MEDIA_DESCRIPTOR_FLOPPY_180K           0xFC
#define LOADER_FAT_MEDIA_DESCRIPTOR_FLOPPY_360K           0xFD
#define LOADER_FAT_MEDIA_DESCRIPTOR_FLOPPY_160K           0xFE
#define LOADER_FAT_MEDIA_DESCRIPTOR_FLOPPY_320K_2P        0xFF


#define LOADER_FAT_FSINFO_LEAD_SIGNATURE   0x41615252
#define LOADER_FAT_FSINFO_STRUCT_SIGNATURE 0x61417272
#define LOADER_FAT_FSINFO_TRAIL_SIGNATURE  0xAA550000


#define LOADER_FAT_DIRENT_NAM 0
#define LOADER_FAT_DIRENT_EXT 8
#define LOADER_FAT_DIRENT_ATR 11
#define LOADER_FAT_DIRENT_RES 12
#define LOADER_FAT_DIRENT_CTT 13
#define LOADER_FAT_DIRENT_CRT 14
#define LOADER_FAT_DIRENT_CRD 16
#define LOADER_FAT_DIRENT_LAD 18
#define LOADER_FAT_DIRENT_FCH 20
#define LOADER_FAT_DIRENT_LMT 22
#define LOADER_FAT_DIRENT_LMD 24
#define LOADER_FAT_DIRENT_FCL 26
#define LOADER_FAT_DIRENT_FIS 28

#define LOADER_FAT_LFNENT_ORD 0
#define LOADER_FAT_LFNENT_NA1 1
#define LOADER_FAT_LFNENT_ATR 11
#define LOADER_FAT_LFNENT_RES 12
#define LOADER_FAT_LFNENT_CHE 13
#define LOADER_FAT_LFNENT_NA2 14
#define LOADER_FAT_LFNENT_RES16 26
#define LOADER_FAT_LFNENT_NA3 28

#define LOADER_FAT_DIRENT_SIZE 32

#define LOADER_FAT_ENTRY_FREE         0x00
#define LOADER_FAT_ENTRY_DELETED      0xE5
#define LOADER_FAT_ENTRY_KANJI_ESCAPE 0x05

#define LOADER_FAT_LFN_ATTRIBUTE 0x0F

#define LOADER_FAT_ENTRY_READONLY     0x01
#define LOADER_FAT_ENTRY_HIDDEN       0x02
#define LOADER_FAT_ENTRY_SYSTEM       0x04
#define LOADER_FAT_ENTRY_VOLUME_LABEL 0x08
#define LOADER_FAT_ENTRY_DIRECTORY    0x10
#define LOADER_FAT_ENTRY_ARCHIVE      0x20


/*

    bootsector:
        u8 jmp[3]
        header
        u8 code[448/420] // 448 if FAT12/FAT16, 420 if FAT32
        u8 signature[2]

    header:
        u8 oemIdentifier[8]
        
        u16 bytesPerSector
        u8 sectorsPerCluster
        u16 reservedSectors

        u8 fatCount
        u16 rootDirEntryCount
        u16 totalSectors

        u8 mediaDescriptor

        u16 fatSize

        u16 sectorsPerTrack
        u16 numberOfHeads

        u32 hiddenSectors
        u32 largeTotalSectors

        { // if FAT32
            u32 fatSize32
            u16 extFlags
            u16 fsVersion
            u32 rootCluster
            u16 fsInfoSector
            u16 backupBootsector
            u8 reserved[12]
        }

        u8 driveNumber

        u8 reserved
        u8 bootSignature

        { // if extended boot signature
            u32 volumeID
        }

        { // if extended boot signature or extended boot signature old
            u8 volumeLabel[11]
            u8 filesystemType[8]
        }

    fs_info:
        u32 leadSignature
        u8 reserved[480]
        u32 structSignature
        u32 freeClusterCount
        u32 nextFreeCluster
        u8 reserved[12]
        u32 trailSignature


    directory_entry:
        u8 name[8]
        u8 ext[3]

        u8 attribute

        u8 reserved

        u8 creationTimeTenths
        u16 creationTime
        u16 creationDate

        u16 lastAccessDate

        u16 firstClusterHigh

        u16 lastModificationTime
        u16 lastModificationDate

        u16 firstCluster

        u32 fileSize

    lfn_entry:
        u8 order
        
        u16 name1[5]

        u8 attribute
        u8 reserved
        u8 checksum

        u16 name2[6]

        u16 reserved

        u16 name3[2]

*/


typedef enum
{
    FAT_12,
    FAT_16,
    FAT_32
} FAT_Version;

#define FAT_ACTIVE_ALL 0xFFFF

typedef struct
{
    Disk_Device deviceData;
    Disk_Device* usedDevice;

    uint8_t* buffer;

    FAT_Version version;

    uint32_t fatSector;
    uint32_t fatSize;

    uint32_t dataSector;
    uint32_t dataSize;

    uint32_t bytesPerCluster;
    uint32_t totalSectors;
    uint32_t totalClusters;

    union
    {
        struct
        {
            uint32_t rootDirCluster;
            uint16_t backupBootsector;
        } fat32;
        struct
        {
            uint32_t rootDirSector;
            uint16_t rootDirEntryCount;
        } fat12_16;
    } specific;

    uint16_t bytesPerSector;
    uint16_t sectorsPerCluster;
    uint16_t reservedSectors;

    uint16_t activeFat;

    uint8_t fatCount;
    
    bool readWithLFN;
    bool useDevice;
} FAT_Data;

typedef struct
{
    uint32_t currentCluster;
    uint32_t startCluster;
    bool is_fat12_16_root;
} FAT_File_Extra;


bool FAT_Open(Filesystem* out, Disk_Device* device);


typedef enum
{
    FAT_CLUSTER_NORMAL,
    FAT_CLUSTER_FREE,
    FAT_CLUSTER_BAD,
    FAT_CLUSTER_EOC,
    FAT_CLUSTER_ERROR
} FAT_ClusterInfo;

FAT_ClusterInfo FAT_Cluster(FAT_Data* data, uint32_t cluster);
bool FAT_ReadFAT(FAT_Data* data, uint32_t cluster, uint32_t* out);

static inline Disk_SectorSize FAT_GetClusterStart(FAT_Data* data, uint32_t cluster)
{
    return (uint64_t)(cluster - 2) * (uint64_t)data->sectorsPerCluster + (uint64_t)data->dataSector;
}

uint16_t FAT1X_ReadRootDirectoryEntries(FAT_Data* data, uint16_t index, uint16_t count, uint8_t* out);


void FAT_LFN_ExtractChars(const void* lfn, uint16_t out[13]);
uint8_t FAT_LFN_Checksum(const uint8_t shortName[11]);

void FAT_BuildShortName(const uint8_t rawName[11], char out[13]);


void FAT_Close(Filesystem* fs);
bool FAT_GetRoot(Filesystem* fs, File* rootOut);
void FAT_CloseFile(Filesystem* fs, File* file);

bool FAT_Dir_GetEntryCount(Filesystem* fs, File* dir, File_Size* entryCountOut);
bool FAT_Dir_Reset(Filesystem* fs, File* dir);
bool FAT_Dir_ReadEntry(Filesystem* fs, File* dir, File* entryOut, char* nameOut);
bool FAT_Dir_LookupEntry(Filesystem* fs, File* dir, const char* name, File* entryOut);

File_Size FAT_File_Read(Filesystem* fs, File* file, void* buffer, File_Size size);
bool FAT_File_Seek(Filesystem* fs, File* file, File_Size pos);


#ifdef __cplusplus
}
#endif

#endif
