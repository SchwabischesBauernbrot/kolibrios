
#define _BUILD_DLL
#include <sys/ksys.h>

extern const struct IMPORTING_SYMBOL _libs_import_start[];

extern void* (*__libc_lib_init_mem_alloc)(size_t);
extern void (*__libc_lib_init_mem_free)(void*);
extern void* (*__libc_lib_init_mem_realloc)(void*, size_t);
extern ksys_dll_t* (*__libc_lib_init_dll_load)(const char*);

struct import_library {
    const char* name;
    ksys_dll_t* symbols;
    struct import_library* last;
};


const char lib_init_str[] = "lib_init";

static struct import_library* root = NULL;

static int strcmp(const char* s1, const char* s2)
{
    int d0, d1;
    register int __res;
    __asm__ __volatile__(
        "1:\tlodsb\n\t"
        "scasb\n\t"
        "jne 2f\n\t"
        "testb %%al,%%al\n\t"
        "jne 1b\n\t"
        "xorl %%eax,%%eax\n\t"
        "jmp 3f\n"
        "2:\tsbbl %%eax,%%eax\n\t"
        "orb $1,%%al\n"
        "3:"
        : "=a"(__res), "=&S"(d0), "=&D"(d1)
        : "1"(s1), "2"(s2));
    return __res;
}

static struct import_library* find_library(const char* name)
{
    struct import_library* i = root;
    while (i) {
        if (strcmp(i->name, name) == 0) {
            return i;
        }
        i = i->last;
    }
    return NULL;
}

int __libc_load_obj_deps()
{
    if (!__libc_lib_init_dll_load || !__libc_lib_init_mem_alloc || !__libc_lib_init_mem_free) {
        return -2;
    }

    {
        const struct IMPORTING_SYMBOL* i = &_libs_import_start[0];
        while (i && i->lib && i->name && i->ptr) {

            ksys_dll_t* import_table;

            struct import_library* lib = find_library(i->lib);

            if (!lib) {
                import_table = _ksys_dlopen(i->lib);

                if (!import_table)
                    return 1;

                lib = (struct import_library*)__libc_lib_init_mem_alloc(sizeof(struct import_library));

                lib->name = i->lib;
                lib->symbols = import_table;
                lib->last = root;

                root = lib;

                void* lib_init = _ksys_dlsym(import_table, lib_init_str);
                int err;
                asm_inline(
                    "call *%5"
                    : "=a"(err)
                    : "a"(__libc_lib_init_mem_alloc),
                    "b"(__libc_lib_init_mem_free),
                    "c"(__libc_lib_init_mem_realloc),
                    "d"(__libc_lib_init_dll_load),
                    "r"(lib_init)
                    : "cc", "memory");
            }

            import_table = lib->symbols;

            *((void**)i->ptr) = _ksys_dlsym(import_table, i->name);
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
    }

    {
        struct import_library* i = root;
        while (i) {
            struct import_library* j = i->last;
            __libc_lib_init_mem_free(i);
            i = j;
        }
    }

    return 0;
}

__attribute__((weak)) void dll_entry()
{
}

extern int (*lib_init)();

const ksys_dll_t __libc_MINIMAL_EXPORT __attribute__((section(".data_I_export"), used)) = {
    .func_name = (char*)&lib_init_str, 
    .func_ptr=&lib_init
};

