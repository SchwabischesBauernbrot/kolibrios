format ELF
section '.text' executable


public lib_init
public lib_init as '_lib_init'

public mem.alloc
public mem.alloc as '___libc_lib_init_mem_alloc'

public mem.free
public mem.free as '___libc_lib_init_mem_free'

public mem.realloc
public mem.realloc as '___libc_lib_init_mem_realloc'

public dll.load
public dll.load as '___libc_slib_init_dll_load'

extrn __libc_load_obj_deps

lib_init:
    mov	[mem.alloc], eax
	mov	[mem.free], ebx
	mov	[mem.realloc], ecx
	mov	[dll.load], edx
    call __libc_load_obj_deps
    ret




section '.bss'
mem.alloc   dd ? ;функция для выделения памяти
mem.free    dd ? ;функция для освобождения памяти
mem.realloc dd ? ;функция для перераспределения памяти
dll.load    dd ?
