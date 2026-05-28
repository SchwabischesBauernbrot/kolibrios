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
        _libs_import_start = .;
        
        KEEP(*(.data_I_imports))
        
        LONG(0);
        LONG(0);
        LONG(0);
        
        _libs_import_end = .;
        . = ALIGN(4);


        EXPORTS = .;
        
        KEEP(*(.data_I_exports))

        LONG(0);
        LONG(0);
        
        _EXPORTS_END = .;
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
