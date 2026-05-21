
#define _BUILD_DLL
#include <sys/ksys.h>

extern const struct IMPORTING_SYMBOL _libs_import_start[];

int __libc_load_obj_deps()
{
    const struct IMPORTING_SYMBOL* i = &_libs_import_start[0];
    while (i && i->lib && i->name && i->ptr) {

        ksys_dll_t* lib = _ksys_dlopen(i->lib);
        if (!lib)
            return 1;

        *((void**)i->ptr) = _ksys_dlsym(lib, i->name);
        if (!*((void**)i->ptr)) {
            _ksys_debug_puts("Failed load ");
            _ksys_debug_puts(i->name);
            _ksys_debug_puts(" from ");
            _ksys_debug_puts(i->lib);
            _ksys_debug_putc('\n');
            return -1;
        }
        i++;
    }
    return 0;
}
