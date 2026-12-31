#ifndef LOADER_FILESYSTEM_H
#define LOADER_FILESYSTEM_H


#include <bool.h>
#include <types.h>
#include <device.h>


#ifdef __cplusplus
extern "C" {
#endif


/*
    TODO: Better .. handling
    TODO: dupFile operation
    TODO: Separating open file and file itself
*/


#define FILE_NAME_MAX 511


typedef uint64_t File_Size;

typedef uint32_t File_Type;
#define FILE_TYPE_FILE 0
#define FILE_TYPE_DIRECTORY 1

typedef struct File
{
    void* extra;
    File_Size pos;

    File_Size size;
    File_Type type;
} File;

typedef struct Filesystem Filesystem;

struct Filesystem_Operations
{
    // General
    void (*close)(Filesystem* fs);
    bool (*getRoot)(Filesystem* fs, File* rootOut);
    void (*closeFile)(Filesystem* fs, File* file);

    // Directories
    bool (*dir_getEntryCount)(Filesystem* fs, File* dir, File_Size* entryCountOut);
    bool (*dir_reset)(Filesystem* fs, File* dir);
    bool (*dir_readEntry)(Filesystem* fs, File* dir, File* entryOut, char nameOut[FILE_NAME_MAX + 1]);
    bool (*dir_lookupEntry)(Filesystem* fs, File* dir, const char* name, File* entryOut);

    // File
    File_Size (*file_read)(Filesystem* fs, File* file, void* buffer, File_Size size);
    bool (*file_seek)(Filesystem* fs, File* file, File_Size pos);

    // Info
    bool caseSensitive;
};

struct Filesystem
{
    Disk_Device* device;

    struct Filesystem_Operations* operations;
    void* data;
};

bool Filesystem_Open(Filesystem* out, Disk_Device* device);

bool Filesystem_GetEntry(Filesystem* filesystem, const char* path, File* wd, File* out);


#ifdef __cplusplus
}
#endif

#endif
