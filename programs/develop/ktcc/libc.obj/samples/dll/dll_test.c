#define _BUILD_DLL
#include <stdio.h>
#include <sys/ksys.h>
#include "depend_dll_test.h"

DLLEXPORT(Hello, void, void)
{
    printf("Hello World\n");
    D_HELLO();
}

