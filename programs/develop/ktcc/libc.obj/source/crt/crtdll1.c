#define _BUILD_DLL
#include <sys/ksys.h>

struct IMPORT_LIST
{
	const char *lib;
	const struct IMPORTING_SYMBOL *symbols;
};

extern const struct IMPORTING_SYMBOL _libs_import_start[];

const static struct IMPORT_LIST IMPORT[] = {
	{
		"/sys/lib/libc.obj",
		_libs_import_start
	},
	{NULL, NULL}};

int __libc_load_obj_deps()
{
	_ksys_debug_puts("load deps\n");
	struct IMPORT_LIST *i = &IMPORT[0];
	while (i->lib && i->symbols)
	{
		_ksys_debug_puts("load ");
		_ksys_debug_puts(i->lib);
		_ksys_debug_putc('\n');

		ksys_dll_t *lib = _ksys_dlopen(i->lib);
		if (!lib)
			return 1;

		if(!i->symbols)
			_ksys_debug_puts("symbols list is NULL\n");

		struct IMPORTING_SYMBOL *j = &i->symbols[0];
		if (!j->name)
			_ksys_debug_puts("nothing to import\n");

		while (j->name && j->ptr)
		{
			_ksys_debug_puts("load ");
			_ksys_debug_puts(j->name);
			_ksys_debug_putc('\n');
			*((void**)j->ptr) = _ksys_dlsym(lib, j->name);
			if (!*((void**)j->ptr))
			{
				_ksys_debug_puts("Fail load ");
				_ksys_debug_puts(j->name);
				_ksys_debug_putc('\n');
				//return -1;
			}
			j++;
		}
		i++;
	}
	return 0;
}
