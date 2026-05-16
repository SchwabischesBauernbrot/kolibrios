#ifndef _DIR_H_
#define _DIR_H_

#include <stddef.h>

char* DLLAPI(getcwd, char* buf, unsigned size);
void DLLAPI(setcwd, const char* cwd);
int DLLAPI(rmdir, const char* dir);
int DLLAPI(mkdir, const char* dir);

#endif