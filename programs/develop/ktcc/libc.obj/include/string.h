#ifndef _STRING_H_
#define _STRING_H_

#include <stddef.h>

void* DLLAPI(memccpy, void* restrict dest, const void* restrict src, int c, size_t n);

#ifdef __TINYC__
extern void* memcpy(void* s1, const void* s2, size_t n);
extern void* memset(void* s, int c, size_t n);
extern void* memmove(void* s1, const void* s2, size_t n);
#else
void* DLLAPI(memcpy, void* s1, const void* s2, size_t n);
void* DLLAPI(memset, void* s, int c, size_t n);
void* DLLAPI(memmove, void* s1, const void* s2, size_t n);
#endif

char* DLLAPI(strcpy, char* s1, const char* s2);
char* DLLAPI(strncpy, char* s1, const char* s2, size_t n);
char* DLLAPI(strcat, char* s1, const char* s2);
char* DLLAPI(strncat, char* s1, const char* s2, size_t n);
int DLLAPI(memcmp, const void* s1, const void* s2, size_t n);
int DLLAPI(strcmp, const char* s1, const char* s2);
int DLLAPI(strcoll, const char* s1, const char* s2);
int DLLAPI(strncmp, const char* s1, const char* s2, size_t n);
size_t DLLAPI(strxfrm, char* s1, const char* s2, size_t n);
void* DLLAPI(memchr, const void* s, int c, size_t n);
char* DLLAPI(strchr, const char* s, int c);
size_t DLLAPI(strcspn, const char* s1, const char* s2);
char* DLLAPI(strpbrk, const char* s1, const char* s2);
char* DLLAPI(strrchr, const char* s, int c);
size_t DLLAPI(strspn, const char* s1, const char* s2);
char* DLLAPI(strstr, const char* s1, const char* s2);
char* DLLAPI(strtok, char* s1, const char* s2);
char* DLLAPI(strtok_r, char* s1, const char* s2, char** saveptr);
char* DLLAPI(strerror, int errnum);
size_t DLLAPI(strlen, const char* s);
char* DLLAPI(strrev, char* str);
char* DLLAPI(strdup, const char* str);

#endif
