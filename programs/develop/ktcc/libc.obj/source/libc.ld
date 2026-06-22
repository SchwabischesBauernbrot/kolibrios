OUTPUT_FORMAT("pe-i386")
OUTPUT_ARCH(i386)

SECTIONS
{
    .text : {
        *(.text)
        . = ALIGN(4);
    }

    .rodata : {
        *(.rodata)
        *(.rodata.*)
        
        . = ALIGN(4);

        __mutex_init_start = .;
        KEEP(*(.mutex_init_array))
        __mutex_init_end = .;
        
        . = ALIGN(4);
    }

    .data : {
        *(.data)
        . = ALIGN(4);
    }

    .bss : {
        *(.bss)
        *(COMMON)
        . = ALIGN(4);
    }
}
