; String manipulation utilitiess

; Copies a zero-terminated string from a source memory address
; to a destination memory address.
; parameters:
; * esi = pointer to the source string
; * edi = pointer to the destination buffer
copy_sz:
        xor     eax, eax
        cld
@@:
        lodsb
        stosb
        test    al, al
        jnz     @b
        ret