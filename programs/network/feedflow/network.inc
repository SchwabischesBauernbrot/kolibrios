; ==========================================
; Network Interface
;===========================================

include "../../develop/libraries/http/http.inc"

INITIAL_BUFFER_CAPACITY = 65536

virtual at 0
        http_msg http_msg
end virtual

; Downloads a file over HTTP in streaming mode into a dynamically
; allocated heap buffer, resizing as needed and null-terminating it.
; parameters:
; * eax = pointer to the ASCIIZ string containing the target URL
; returned values:
; * eax = pointer to the downloaded buffer (0 = Error)
; * ebx = error code if eax is 0 (1 = Network error, 2 = Mem error, otherwise http_msg.flags)
;   otherwise size of the downloaded buffer
download:
        push    eax
        mov     [buffer_offset], 0
        mov     [buffer_capacity], INITIAL_BUFFER_CAPACITY
        mcall   SF_SYS_MISC, SSF_MEM_ALLOC, [buffer_capacity]
        test    eax, eax
        jz      .mem_err
        mov     [buffer_ptr], eax

        pop     eax
        invoke  HTTP_get, eax, 0, FLAG_STREAM or FLAG_REUSE_BUFFER, 0
        test    eax, eax
        jz      .network_err
        mov     [identifier], eax

  .download_loop:
        invoke  HTTP_receive, [identifier]
        test    eax, eax
        jz     .got_data
        jmp    .download_loop

  .got_data:
        mov     ebp, [identifier]
        test    [ebp + http_msg.flags], 0xffff0000       ; error?
        jnz     .http_error

        mov     ecx, [ebp + http_msg.content_received]   ; bytes downloaded so far
        sub     ecx, [buffer_offset]
        jz      .check_done

        mov     eax, [ebp + http_msg.content_received]
        add     eax, 1                                   ; null terminator
        cmp     eax, [buffer_capacity]
        jle     .append_data

  .double_capacity:
        shl     [buffer_capacity], 1
        cmp     eax, [buffer_capacity]
        jg      .double_capacity

        mcall   SF_SYS_MISC, SSF_MEM_REALLOC, [buffer_capacity], [buffer_ptr]
        test    eax, eax
        jz      .mem_err
        mov     [buffer_ptr], eax

  .append_data:
        mov     esi, [ebp + http_msg.content_ptr]
        mov     edi, [buffer_ptr]
        add     edi, [buffer_offset]
        mov     ecx, [ebp + http_msg.content_received]
        sub     ecx, [buffer_offset]
        cld
        rep movsb

        mov     eax, [ebp + http_msg.content_received]
        mov     [buffer_offset], eax

  .check_done:
        test    dword [ebp + http_msg.flags], FLAG_GOT_ALL_DATA
        jz      .download_loop

        mov     edi, [buffer_ptr]
        add     edi, [buffer_offset]
        mov     byte [edi], 0

        invoke  HTTP_free, [identifier]
        mov     eax, [buffer_ptr]
        mov     ebx, [buffer_offset]
        ret

  .network_err:
        mov     eax, 0
        mov     ebx, 1
        ret

  .mem_err:
        mov     eax, 0
        mov     ebx, 2
        ret

  .http_error:
        invoke  HTTP_free, [identifier]
        mov     eax, 0
        mov     ebx, [ebp + http_msg.flags]
        ret

;=====================================================================

iglobal
buffer_offset   dd ?
identifier      dd ?
buffer_capacity dd ?
buffer_ptr      dd ?
endg

uglobal
endg
