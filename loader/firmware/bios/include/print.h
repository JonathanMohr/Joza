#ifndef LOADER_PRINT_H
#define LOADER_PRINT_H


#include <bool.h>
#include <types.h>


#ifdef __cplusplus
extern "C" {
#endif


bool Clear(void);
bool PutChar(char c);
bool PutString(const char* str);
bool PutData(const void* data, size_t len);


#ifdef __cplusplus
}
#endif

#endif
