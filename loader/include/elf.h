#ifndef LOADER_ELF_H
#define LOADER_ELF_H


#include <bool.h>
#include <filesystem.h>


#ifdef __cplusplus
extern "C" {
#endif


bool ELF_LoadKernel(uphysptr_t addressSpace, Filesystem* fs, File* file, uvirtptr_t* entryPointOut);


#ifdef __cplusplus
}
#endif

#endif
