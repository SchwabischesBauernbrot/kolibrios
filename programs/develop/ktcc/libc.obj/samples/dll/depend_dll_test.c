#define _BUILD_DLL
#include <stdio.h>

DLLEXPORT(D_HELLO, void, void)
{
    printf("Hello from depend library");
}
