#include <fat/fat.h>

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
