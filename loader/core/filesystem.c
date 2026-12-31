#include <filesystem.h>

#include <base.h>
#include <memory.h>

#include <fat/fat.h>

bool Filesystem_Open(Filesystem* out, Disk_Device* device)
{
    if (device->sectorSize > SIZE_MAX)
        return false;

    bool result = false;

    if (FAT_Open(out, device))
        result = true;

    return result;
}

bool Filesystem_GetEntry(Filesystem* filesystem, const char* path, File* wd, File* out)
{
    File newFile;
    bool closeWd = false;

    if (*path == '/' || !wd)
    {
        if (!filesystem->operations->getRoot(filesystem, &newFile))
            return false;

        wd = &newFile;
        closeWd = true;
    }

    const char* pathPtr = path;
    size_t longestPart = 0;
    size_t currentRun = 0;
    while (*pathPtr)
    {
        if (*pathPtr == '/')
            currentRun = 0;
        else
            currentRun++;

        if (currentRun > longestPart)
            longestPart = currentRun;
        pathPtr++;
    }

    size_t nameOffset;
    char* nameBuffer = malloc(longestPart + 1);
    if (!nameBuffer)
    {
        if (closeWd == true) filesystem->operations->closeFile(filesystem, wd);
        return false;
    }

    pathPtr = path;
    while (*pathPtr)
    {
        while (*pathPtr == '/')
            pathPtr++;

        nameOffset = 0;
        while (*pathPtr && *pathPtr != '/')
            nameBuffer[nameOffset++] = *pathPtr++;
        nameBuffer[nameOffset] = '\0';

        const size_t nameLen = nameOffset;
        if (nameLen == 0)
            continue;

        if (nameLen == 1 && nameBuffer[0] == '.')
            continue;

        if (nameLen == 2 && nameBuffer[0] == '.' && nameBuffer[1] == '.')
        {
            // TODO: Handle ..
            continue;
        }

        File nextFile;
        if (!filesystem->operations->dir_lookupEntry(filesystem, wd, nameBuffer, &nextFile))
        {
            free(nameBuffer);
            if (closeWd == true) filesystem->operations->closeFile(filesystem, wd);
            return false;
        }

        if (closeWd == true) filesystem->operations->closeFile(filesystem, wd);

        newFile = nextFile;
        wd = &newFile;
        closeWd = true;
    }

    free(nameBuffer);

    *out = *wd;
    return true;
}
