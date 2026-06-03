; String manipulation utilitiess

; Safely copies a string, up to a maximum of
; ecx bytes, always forcing a null terminator.
; parameters:
; * esi = pointer to the source string
; * edi = pointer to the destination buffer
; * ecx = maximum buffer size in bytes
copy_sz:
        test    ecx, ecx
        jz      .end

        dec     ecx             ; for \0
        jz      .write_null

        xor     eax, eax
        cld
  @@:
        lodsb
        stosb
        test    al, al
        jz     .end
        dec     ecx
        test    ecx, ecx
        jnz     @b

  .write_null:
        mov     byte [edi], 0

  .end:
        ret
