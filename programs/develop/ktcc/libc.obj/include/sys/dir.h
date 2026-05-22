#ifndef _DIR_H_
#define _DIR_H_

#include <stddef.h>

char* LIBC_DLLAPI(getcwd, char* buf, unsigned size);
void LIBC_DLLAPI(setcwd, const char* cwd);
int LIBC_DLLAPI(rmdir, const char* dir);
int LIBC_DLLAPI(mkdir, const char* dir);

#endif