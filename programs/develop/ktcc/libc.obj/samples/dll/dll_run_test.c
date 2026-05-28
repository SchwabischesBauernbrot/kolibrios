#include <stdio.h>
#include <stdlib.h>
#include <sys/ksys.h>

int main()
{
    ksys_dll_t* dll = _ksys_dlopen("/sys/lib/dll.obj");
    if (!dll)
        exit(1);

    ksys_dll_t* (*load)(const char*) = _ksys_dlsym(dll, "dll_loadlib");
    if (!load)
        exit(2);

    ksys_dll_t* l = load("dll_test.obj");
    if (!l)
        exit(3);

    void (*hello)() = _ksys_dlsym(l, "Hello");
    if (!hello)
        exit(4);
        
    hello();

    return 0;
}
