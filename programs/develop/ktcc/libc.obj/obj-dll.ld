OUTPUT_FORMAT("pe-i386")
OUTPUT_ARCH(i386)

SECTIONS
{
    .text : {
        *(.text)
        . = ALIGN(4);
    }

    .data : {
        *(.data)
        
        . = ALIGN(4);
        _libs_import_start = .;    /* Маркер начала массива */
        
        KEEP(*(.data$I_imports))   /* GNU ld собирает сюда данные из COFF-файлов TCC */
        
        LONG(0);                   /* NULL-терминатор lib */
        LONG(0);                   /* NULL-терминатор name */
        LONG(0);                   /* NULL-терминатор ptr */
        
        _libs_import_end = .;      /* Маркер конца */
        . = ALIGN(4);
    }

    .bss : {
        *(.bss)
        *(COMMON)
        . = ALIGN(4);
    }
}
