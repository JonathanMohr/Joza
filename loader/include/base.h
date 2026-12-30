#ifndef LOADER_BASE_H
#define LOADER_BASE_H


#include <keyword.h>
#include <types.h>


#ifdef __cplusplus
extern "C" {
#endif


#ifdef __cplusplus
#   define NULL 0
#else
#   define NULL (void*)0
#endif


void* memcpy(void* restrict s1, const void* restrict s2, size_t n);
void* memmove(void* s1, const void* s2, size_t n);
void* memswap(void* restrict s1, void* restrict s2, size_t n);
void* memset(void* s, int c, size_t n);

int memcmp(const void* s1, const void* s2, size_t n);
void* memchr(const void* s, int c, size_t n);
void* memrchr(const void* s, int c, size_t n);


char* strcpy(char* restrict s1, const char* restrict s2);
char* strncpy(char* restrict s1, const char* restrict s2, size_t n);
char* strcat(char* restrict s1, const char* restrict s2);
char* strncat(char* restrict s1, const char* restrict s2, size_t n);

size_t strlen(const char* s);
int strcmp(const char* s1, const char* s2);
int strncmp(const char* s1, const char* s2, size_t n);
char* strchr(const char* s, int c);
char* strnchr(const char* s, int c, size_t n);
char* strrchr(const char* s, int c);
char* strnrchr(const char* s, int c, size_t n);



#ifdef __cplusplus
}
#endif

#endif
