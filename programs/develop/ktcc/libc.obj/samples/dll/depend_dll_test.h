#ifndef DEPEND_DLL_TEST_H
#define DEPEND_DLL_TEST_H

#include <stddef.h>

#ifndef DEPEND_DLL_TEST_H
#define DEPEND_DLL_TEST_H
const static DEPEND_DLL_TEST_LIB_PATH = "depend_dll_test.obj"
#endif 

#define DEPEND_DLL_DLLAPI(func, ...) DLLAPI(DEPEND_DLL_TEST_LIB_PATH, func, __VA_ARGS__)

void DEPEND_DLL_DLLAPI(D_HELLO, void);

#endif
