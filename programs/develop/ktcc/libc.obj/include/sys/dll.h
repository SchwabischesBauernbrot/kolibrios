#ifndef LIBC_DLL_H
#define LIBC_DLL_H

struct IMPORTING_SYMBOL {
    const char* lib;
    const char* name;
    void** ptr;
};

#define IMPORT_SYMBOL(lib, ptr)                           \
    const struct IMPORTING_SYMBOL __sym_##ptr             \
        __attribute__((section(".data_I_imports"), used)) \
        = {                                               \
              .lib = lib,                                 \
              .name = #ptr,                               \
              .ptr = (void**)&ptr                         \
          }

#define DLLEXPORT(func_name, return_type, ...)           \
    return_type func_name(__VA_ARGS__);                  \
    const struct ksys_dll_t entry_##func_name            \
        __attribute__((section(".data_I_export"), used)) \
        = {                                              \
              .func_name = #func_name,                   \
              .func_ptr = (void*)&func_name              \
          };                                             \
    return_type func_name(__VA_ARGS__)

#endif