#include <fat/fat.h>

bool FAT_GetRoot(Filesystem* fs, File* rootOut)
{
    // TODO
    (void)fs;
    (void)rootOut;
    return false;
}

void FAT_CloseFile(Filesystem* fs, File* file)
{
    // TODO
    (void)fs;
    (void)file;
}


bool FAT_Dir_GetEntryCount(Filesystem* fs, File* dir, File_Size* entryCountOut)
{
    // TODO
    (void)fs;
    (void)dir;
    (void)entryCountOut;
    return false;
}

bool FAT_Dir_ReadEntry(Filesystem* fs, File* dir, File* entryOut)
{
    // TODO
    (void)fs;
    (void)dir;
    (void)entryOut;
    return false;
}

bool FAT_Dir_LookupEntry(Filesystem* fs, File* dir, const char* name, File* entryOut)
{
    // TODO
    (void)fs;
    (void)dir;
    (void)name;
    (void)entryOut;
    return false;
}


File_Size FAT_File_Read(Filesystem* fs, File* file, void* buffer, File_Size size)
{
    // TODO
    (void)fs;
    (void)file;
    (void)buffer;
    (void)size;
    return 0;
}

bool FAT_File_Seek(Filesystem* fs, File* file, File_Size pos)
{
    // TODO
    (void)fs;
    (void)file;
    (void)pos;
    return false;
}
