; String manipulation utilitiess

; Safely copies a string, up to a maximum of
; ecx bytes, always forcing a null terminator.
; parameters:
; * esi = source string
; * edi = destination buffer address
; * ecx = maximum buffer size in bytes
; returned values:
; * eax = copied string length, -1 if truncated
; or maximum buffer size is 0
copy_sz:
        test    ecx, ecx
        jz      .err_empty

        push    edi
        push    ecx
        call    str_len
        cmp     eax, -1
        jne     @f
        pop     ecx
        pop     edi
        dec     ecx              ; for \0
        jz      .write_null
        jmp     .copy

  @@:
        pop     ecx
        pop     edi
        mov     ecx, eax
  .copy:
        cld
        rep     movsb
  .write_null:
        mov     byte [edi], 0
        ret

  .err_empty:
        mov     eax, -1
        ret

; Computes the len of the passed string (not including the
; null terminator) up to max ecx bytes
; parameters:
; * esi = string
; * ecx = max bytes
; returned values:
; * eax = string length, -1 if no terminator found within bounds
; Note: destroys edi and consumes ecx
str_len:
        mov     edi, esi
        xor     al, al
        cld
        repne   scasb
        jnz     .err
        mov     eax, edi
        sub     eax, esi
        dec     eax
        ret
  .err:
        mov     eax, -1
        ret
