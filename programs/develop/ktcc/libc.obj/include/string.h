#ifndef _STRING_H_
#define _STRING_H_

#include <stddef.h>

void* LIBC_DLLAPI(memccpy, void* restrict dest, const void* restrict src, int c, size_t n);

#ifdef __TINYC__
extern void* memcpy(void* s1, const void* s2, size_t n);
extern void* memset(void* s, int c, size_t n);
extern void* memmove(void* s1, const void* s2, size_t n);
#else
void* LIBC_DLLAPI(memcpy, void* s1, const void* s2, size_t n);
void* LIBC_DLLAPI(memset, void* s, int c, size_t n);
void* LIBC_DLLAPI(memmove, void* s1, const void* s2, size_t n);
#endif

char* LIBC_DLLAPI(strcpy, char* s1, const char* s2);
char* LIBC_DLLAPI(strncpy, char* s1, const char* s2, size_t n);
char* LIBC_DLLAPI(strcat, char* s1, const char* s2);
char* LIBC_DLLAPI(strncat, char* s1, const char* s2, size_t n);
int LIBC_DLLAPI(memcmp, const void* s1, const void* s2, size_t n);
int LIBC_DLLAPI(strcmp, const char* s1, const char* s2);
int LIBC_DLLAPI(strcoll, const char* s1, const char* s2);
int LIBC_DLLAPI(strncmp, const char* s1, const char* s2, size_t n);
size_t LIBC_DLLAPI(strxfrm, char* s1, const char* s2, size_t n);
void* LIBC_DLLAPI(memchr, const void* s, int c, size_t n);
char* LIBC_DLLAPI(strchr, const char* s, int c);
size_t LIBC_DLLAPI(strcspn, const char* s1, const char* s2);
char* LIBC_DLLAPI(strpbrk, const char* s1, const char* s2);
char* LIBC_DLLAPI(strrchr, const char* s, int c);
size_t LIBC_DLLAPI(strspn, const char* s1, const char* s2);
char* LIBC_DLLAPI(strstr, const char* s1, const char* s2);
char* LIBC_DLLAPI(strtok, char* s1, const char* s2);
char* LIBC_DLLAPI(strtok_r, char* s1, const char* s2, char** saveptr);
char* LIBC_DLLAPI(strerror, int errnum);
size_t LIBC_DLLAPI(strlen, const char* s);
char* LIBC_DLLAPI(strrev, char* str);
char* LIBC_DLLAPI(strdup, const char* str);

#endif
