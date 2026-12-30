#ifndef LOADER_PRINT_H
#define LOADER_PRINT_H


#include <bool.h>


#ifdef __cplusplus
extern "C" {
#endif


bool Clear(void);
bool PutChar(char c);
bool PutString(const char* str);


#ifdef __cplusplus
}
#endif

#endif
