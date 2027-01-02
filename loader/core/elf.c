#include <elf.h>


/*

    Header:
        u8 ident[16]:
            u8 magic[4]
            u8 class
            u8 endianness
            u8 fileVersion
            u8 osabi
            u8 abiVersion
            u8 padding[7]

        u16 type
        u16 machine
        u32 version

        u32 / u64 entry
        u32 / u64 programHeaderTableOffset
        u32 / u64 sectionHeaderTableOffset

        u32 flags

        u16 headerSize
        u16 programHeaderSize
        u16 programHeaderCount
        u16 sectionHeaderSize

        u16 sectionHeaderCount

        u16 sectionNameStringTableIndex

*/


#define ELF_HEADER_SIZE 64
#define ELF_HEADER_SIZE_32 52
#define ELF_HEADER_SIZE_64 64

#define ELF_HEADER_IDENT_MAGIC 0x464C457F

#define ELF_HEADER_IDENT_CLASS_NONE 0
#define ELF_HEADER_IDENT_CLASS_32   1
#define ELF_HEADER_IDENT_CLASS_64   2

#define ELF_HEADER_IDENT_ENDIANNESS_NONE   0
#define ELF_HEADER_IDENT_ENDIANNESS_LITTLE 1
#define ELF_HEADER_IDENT_ENDIANNESS_BIG    2

#define ELF_HEADER_IDENT_VERSION 1


#define ELF_HEADER_TYPE_NONE 0
#define ELF_HEADER_TYPE_RELOCATABLE 1
#define ELF_HEADER_TYPE_EXECUTABLE 2
#define ELF_HEADER_TYPE_DYNAMIC 3
#define ELF_HEADER_TYPE_CORE 4

#define ELF_HEADER_MACHINE_NONE 0
#define ELF_HEADER_MACHINE_386 3
#define ELF_HEADER_MACHINE_860 7
#define ELF_HEADER_MACHINE_960 19
#define ELF_HEADER_MACHINE_IA_64 50
#define ELF_HEADER_MACHINE_X86_64 62

#define ELF_HEADER_VERSION_NONE 0
#define ELF_HEADER_VERSION_CURRENT 1



bool ELF_LoadKernel(uphysptr_t addressSpace, Filesystem* fs, File* file, uvirtptr_t* entryPointOut)
{
    uint8_t headerBuffer[ELF_HEADER_SIZE];

    // TODO
    (void)headerBuffer;
    (void)addressSpace;
    (void)fs;
    (void)file;
    (void)entryPointOut;
    return false;
}
