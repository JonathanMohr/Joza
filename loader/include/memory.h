#ifndef LOADER_MEMORY_H
#define LOADER_MEMORY_H

#include <types.h>

#ifdef __cplusplus
extern "C" {
#endif


void* malloc(size_t size);
void free(void* ptr);


#ifdef __cplusplus
}
#endif

#endif
